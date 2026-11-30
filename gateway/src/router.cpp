/// @file        router.cpp
/// @brief       网关路由实现
/// @author      jyoushitou
/// @date        2026-11-13
/// @copyright   Copyright (c) 2026

#include "router.h"

#include "Utils.h"

#include <boost/json.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

namespace Gateway
{
    std::atomic<unsigned long long> Router::requestSeq_{0};

    namespace
    {
        Net::Server::HttpServer::ResponseHeaders JsonHeaders(const std::string& requestId);

        std::string LowerCopy(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return value;
        }

        std::string Trim(std::string value)
        {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) return {};
            const auto last = value.find_last_not_of(" \t\r\n");
            return value.substr(first, last - first + 1);
        }

        std::string HeaderValue(const std::string& headers, const std::string& name)
        {
            const std::string key = LowerCopy(name) + ":";
            const std::string lower = LowerCopy(headers);
            auto pos = lower.find(key);
            while (pos != std::string::npos)
            {
                auto end = headers.find("\r\n", pos);
                std::string line = headers.substr(pos + key.size(),
                                                  end == std::string::npos ? std::string::npos
                                                                           : end - pos - key.size());
                return Trim(line);
            }
            return {};
        }

        std::string RandomId()
        {
            static std::atomic<unsigned long long> seq{0};
            std::random_device rd;
            std::ostringstream out;
            out << std::hex << static_cast<unsigned long long>(std::time(nullptr)) << '-'
                << static_cast<unsigned long long>(rd()) << '-'
                << static_cast<unsigned long long>(rd()) << '-'
                << (++seq);
            return out.str();
        }

        std::filesystem::path DeviceSessionFile()
        {
            return std::filesystem::current_path() / "data" / "device_sessions.json";
        }

        std::filesystem::path RepositoryRoot()
        {
            auto path = std::filesystem::current_path();
            for (int i = 0; i < 6; ++i)
            {
                if (std::filesystem::exists(path / "data" / "apk" / "latest.apk"))
                    return path;
                if (!path.has_parent_path()) break;
                path = path.parent_path();
            }
            return std::filesystem::current_path();
        }

        void ServeDownload(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                           const Net::Server::HttpServer::Url& url)
        {
            if (url.method != "GET")
            {
                session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                    boost::beast::http::status::method_not_allowed,
                                    JsonHeaders("download"));
                return;
            }
            std::string name;
            std::filesystem::path file;
            const std::string prefix = "/downloads/clients/";
            if (url.target.rfind("/downloads/latest.apk", 0) == 0)
            {
                name = "latest.apk";
                file = RepositoryRoot() / "data" / "apk" / "latest.apk";
            }
            else if (url.target.rfind(prefix, 0) == 0)
            {
                name = url.target.substr(prefix.size());
                const auto query = name.find('?');
                if (query != std::string::npos) name = name.substr(0, query);
                if (name.empty() || name.find('/') != std::string::npos ||
                    name.find('\\') != std::string::npos || name.find("..") != std::string::npos)
                {
                    session->httpReplay("{\"ok\":false,\"error\":\"bad_file\"}",
                                        boost::beast::http::status::bad_request,
                                        JsonHeaders("download"));
                    return;
                }
                file = RepositoryRoot() / "clients" / "electron" / "dist" / name;
                if (!std::filesystem::exists(file))
                    file = RepositoryRoot() / "data" / "clients" / name;
            }
            else
            {
                session->httpReplay("{\"ok\":false,\"error\":\"not_found\"}",
                                    boost::beast::http::status::not_found,
                                    JsonHeaders("download"));
                return;
            }
            std::error_code ec;
            if (!std::filesystem::is_regular_file(file, ec))
            {
                session->httpReplay("{\"ok\":false,\"error\":\"not_found\"}",
                                    boost::beast::http::status::not_found,
                                    JsonHeaders("download"));
                return;
            }
            const auto size = static_cast<unsigned long long>(std::filesystem::file_size(file, ec));
            if (ec)
            {
                session->httpReplay("{\"ok\":false,\"error\":\"stat_failed\"}",
                                    boost::beast::http::status::internal_server_error,
                                    JsonHeaders("download"));
                return;
            }
            unsigned long long begin = 0;
            unsigned long long end = size == 0 ? 0 : size - 1;
            bool partial = false;
            const auto headersLower = LowerCopy(url.headers);
            const auto rangeAt = headersLower.find("range:");
            if (rangeAt != std::string::npos)
            {
                auto lineEnd = headersLower.find("\r\n", rangeAt);
                auto value = headersLower.substr(rangeAt + 6, lineEnd == std::string::npos ? std::string::npos : lineEnd - rangeAt - 6);
                const auto eq = value.find('=');
                if (eq != std::string::npos)
                {
                    value = value.substr(eq + 1);
                    const auto dash = value.find('-');
                    if (dash != std::string::npos)
                    {
                        try
                        {
                            const auto left = value.substr(0, dash);
                            const auto right = value.substr(dash + 1);
                            if (!left.empty()) begin = std::stoull(left);
                            if (!right.empty()) end = std::stoull(right);
                            if (end >= size) end = size == 0 ? 0 : size - 1;
                            if (begin > end || begin >= size)
                            {
                                auto bad = JsonHeaders("download");
                                bad.emplace_back("Content-Range", "bytes */" + std::to_string(size));
                                session->httpReplay("", boost::beast::http::status::range_not_satisfiable, bad);
                                return;
                            }
                            partial = true;
                        }
                        catch (...)
                        {
                            partial = false;
                        }
                    }
                }
            }
            const auto length = end >= begin ? end - begin + 1 : 0;
            std::ifstream stream(file, std::ios::binary);
            if (!stream)
            {
                session->httpReplay("{\"ok\":false,\"error\":\"open_failed\"}",
                                    boost::beast::http::status::internal_server_error,
                                    JsonHeaders("download"));
                return;
            }
            stream.seekg(static_cast<std::streamoff>(begin));
            std::string body(static_cast<std::size_t>(length), '\0');
            if (length) stream.read(body.data(), static_cast<std::streamsize>(length));
            body.resize(static_cast<std::size_t>(stream.gcount()));
            auto headers = JsonHeaders("download");
            headers.emplace_back("Content-Type", "application/octet-stream");
            headers.emplace_back("Content-Disposition", "attachment; filename=\"" + name + "\"");
            headers.emplace_back("Accept-Ranges", "bytes");
            headers.emplace_back("Content-Length", std::to_string(body.size()));
            headers.emplace_back("Cache-Control", "public, max-age=300");
            if (partial)
                headers.emplace_back("Content-Range", "bytes " + std::to_string(begin) + "-" +
                                                          std::to_string(begin + body.size() - 1) + "/" + std::to_string(size));
            session->httpReplay(body, partial ? boost::beast::http::status::partial_content
                                              : boost::beast::http::status::ok,
                                headers);
        }

        Net::Server::HttpServer::ResponseHeaders JsonHeaders(const std::string& requestId)
        {
            return {
                {"Content-Type", "application/json; charset=utf-8"},
                {"X-Request-Id", requestId},
                {"X-Gateway", "hoshinoumi-gateway/26.4.0"},
                {"Access-Control-Allow-Origin", "*"},
                {"Access-Control-Allow-Headers", "authorization, content-type, accept, x-device-id"},
                {"Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS"},
            };
        }


        bool EndsWith(const std::string& value, const std::string& suffix)
        {
            return value.size() >= suffix.size() &&
                   value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        bool StartsWith(const std::string& value, const std::string& prefix)
        {
            return value.rfind(prefix, 0) == 0;
        }

        /// @brief 网关显式 API 路由表；不在表中的 /api/* 一律 404
        bool AllowedApiRoute(const std::string& method, const std::string& path)
        {
            if (method == "GET")
            {
                static const char* kExact[] = {
                    "/api/health", "/api/status", "/api/napcat/status", "/api/avatar", "/api/usage", "/api/memory",
                    "/api/logs", "/api/token", "/api/conversations", "/api/conversations/preferences", "/api/read-state",
                    "/api/commands", "/api/groups", "/api/users", "/api/endpoints", "/api/tools",
                    "/api/persona", "/api/savings", "/api/savings/snapshots",
                    "/api/savings/reconcile", "/api/savings/events", "/api/balance",
                    "/api/savings/init", "/api/savings/overview", "/api/savings/goals", "/api/savings/frozen",
                    "/api/savings/fixed", "/api/savings/funds", "/api/savings/monthly",
                    "/api/finance/audit",
                    "/api/health/summary", "/api/health/init", "/api/push/devices", "/api/push/preferences",
                    "/api/push/outbox", "/api/plugins", "/api/relation",
                    "/api/weekly-plan/weeks", "/api/weekly-plan", "/api/plan",
                    "/api/plan/export", "/api/presence", "/api/state", "/api/reminders",
                    "/api/cron", "/api/diary", "/api/shelf", "/api/history", "/api/search", "/api/stickers", "/api/books", "/api/files",
                };
                for (const auto* item : kExact)
                {
                    if (path == item) return true;
                }
                return StartsWith(path, "/api/persona/export") ||
                       StartsWith(path, "/api/history") ||
                       StartsWith(path, "/api/diary/") ||
                       StartsWith(path, "/api/endpoints/") ||
                       StartsWith(path, "/api/health/meals") || StartsWith(path, "/api/health/exercises") ||
                       StartsWith(path, "/api/books/") ||
                       StartsWith(path, "/api/files/") ||
                       (StartsWith(path, "/api/groups/") && (EndsWith(path, "/admins") || EndsWith(path, "/settings")));
            }
            if (method == "POST")
            {
                static const char* kExact[] = {
                    "/api/chat", "/api/chat/stream", "/api/command", "/api/topic", "/api/read",
                    "/api/persona/import", "/api/persona/activate",
                    "/api/savings/init", "/api/savings/entries", "/api/savings/import", "/api/savings/fixed", "/api/savings/funds/buy", "/api/savings/snapshots",
                    "/api/weekly-plan", "/api/weekly-plan/import", "/api/plan", "/api/plan/import",
                    "/api/health/init", "/api/health/meals", "/api/health/exercises", "/api/health/recognize",
                    "/api/books/refresh", "/api/files/init",
                    "/api/plugins/install", "/api/push/devices", "/api/push/test",
                    "/api/groups", "/api/endpoints", "/api/reminders",
                };
                for (const auto* item : kExact)
                {
                    if (path == item) return true;
                }
                return (StartsWith(path, "/api/messages/") && EndsWith(path, "/recall")) ||
                       (StartsWith(path, "/api/tools/") && EndsWith(path, "/call")) ||
                       (StartsWith(path, "/api/chat/stream/")) ||
                       (StartsWith(path, "/api/endpoints/") && EndsWith(path, "/ack")) ||
                       (StartsWith(path, "/api/reminders/") && EndsWith(path, "/ack")) ||
                       (StartsWith(path, "/api/cron/") && EndsWith(path, "/run")) ||
                       (StartsWith(path, "/api/savings/fixed/") && EndsWith(path, "/settle")) ||
                       (StartsWith(path, "/api/savings/funds/") && EndsWith(path, "/redeem")) ||
                       (StartsWith(path, "/api/plugins/") &&
                        (EndsWith(path, "/toggle") || EndsWith(path, "/approve") || EndsWith(path, "/reject") || EndsWith(path, "/settle"))) ||
                       (StartsWith(path, "/api/files/") && (EndsWith(path, "/complete") || EndsWith(path, "/share"))) ||
                       (StartsWith(path, "/api/groups/") && EndsWith(path, "/admins"));
            }
            if (method == "PUT")
            {
                return (StartsWith(path, "/api/books/") && EndsWith(path, "/progress")) ||
                       (StartsWith(path, "/api/files/") && EndsWith(path, "/chunk"));
            }
            if (method == "PATCH")
            {
                return path == "/api/push/preferences" || StartsWith(path, "/api/memory/items/") ||
                       StartsWith(path, "/api/conversations/") ||
                       (StartsWith(path, "/api/groups/") && EndsWith(path, "/settings"));
            }
            if (method == "DELETE")
            {
                return StartsWith(path, "/api/health/meals/") ||
                       StartsWith(path, "/api/health/exercises/") ||
                       StartsWith(path, "/api/push/devices/") ||
                       StartsWith(path, "/api/memory/items/") ||
                       StartsWith(path, "/api/files/") ||
                       StartsWith(path, "/api/conversations/") ||
                       StartsWith(path, "/api/endpoints/");
            }
            return false;
        }

    } // namespace

    Router::Router(Config cfg)
        : cfg_(std::move(cfg)), auth_(cfg_), backend_(cfg_), probe_(std::make_shared<ProbeState>()),
          limiter_(cfg_.rateLimitCapacity, static_cast<double>(cfg_.rateLimitRefillPerSec))
    {
        LoadDeviceSessions();
        if (cfg_.startupWait)
        {
            StartProbe(true);  // 立即第 1 次；失败后 30s × 5
        }
    }

    void Router::LoadDeviceSessions()
    {
        try
        {
            std::ifstream in(DeviceSessionFile());
            if (!in) return;
            std::stringstream buffer;
            buffer << in.rdbuf();
            const auto parsed = boost::json::parse(buffer.str());
            if (!parsed.is_object()) return;
            const auto& root = parsed.as_object();
            if (!root.contains("devices") || !root.at("devices").is_object()) return;
            std::lock_guard<std::mutex> lock(sessionMutex_);
            for (const auto& item : root.at("devices").as_object())
            {
                const auto& value = item.value().as_object();
                DeviceSession row;
                row.sid = std::string(value.at("sid").as_string());
                row.user = std::string(value.at("user").as_string());
                if (!row.sid.empty() && !row.user.empty())
                    deviceSessions_[std::string(item.key())] = row;
            }
        }
        catch (const std::exception& e)
        {
            Utils::Out::outErr(std::string("[网关] 读设备会话失败: ") + e.what());
        }
    }

    void Router::SaveDeviceSessionsLocked()
    {
        try
        {
            std::filesystem::create_directories(DeviceSessionFile().parent_path());
            boost::json::object devices;
            for (const auto& [device, row] : deviceSessions_)
            {
                boost::json::object value;
                value["sid"] = row.sid;
                value["user"] = row.user;
                devices[device] = value;
            }
            boost::json::object root;
            root["devices"] = devices;
            std::ofstream out(DeviceSessionFile(), std::ios::trunc);
            out << boost::json::serialize(root);
        }
        catch (const std::exception& e)
        {
            Utils::Out::outErr(std::string("[网关] 写设备会话失败: ") + e.what());
        }
    }

    Router::BindResult Router::BindDevice(const std::string& device, const std::string& user)
    {
        std::lock_guard<std::mutex> lock(sessionMutex_);
        const auto it = deviceSessions_.find(device);
        if (it != deviceSessions_.end())
        {
            if (it->second.user != user)
                return {"", true};
            return {it->second.sid, false};
        }
        const std::string sid = RandomId();
        deviceSessions_[device] = {sid, user};
        SaveDeviceSessionsLocked();
        return {sid, false};
    }

    bool Router::SessionActive(const std::string& device, const std::string& sid)
    {
        if (device.empty() || sid.empty()) return false;
        std::lock_guard<std::mutex> lock(sessionMutex_);
        const auto it = deviceSessions_.find(device);
        return it != deviceSessions_.end() && it->second.sid == sid;
    }

    void Router::RevokeDevice(const std::string& device, const std::string& sid)
    {
        std::lock_guard<std::mutex> lock(sessionMutex_);
        const auto it = deviceSessions_.find(device);
        if (it != deviceSessions_.end() && it->second.sid == sid)
        {
            deviceSessions_.erase(it);
            SaveDeviceSessionsLocked();
        }
    }

    std::string Router::NextRequestId()
    {
        return "gw-" + std::to_string(++requestSeq_);
    }

    void Router::Handle(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                        const Net::Server::HttpServer::Url& url)
    {
        const auto started = std::chrono::steady_clock::now();
        auto cost_ms = [&started]()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started).count();
        };

        if (url.target.rfind("/api/", 0) == 0)
        {
            const std::string ip = url.requestIP.empty() ? "0.0.0.0" : url.requestIP;
            if (!limiter_.Allow(ip))
            {
                const std::string rid = NextRequestId();
                Audit("", url.target, 429, cost_ms(), ip, rid);
                auto headers = JsonHeaders(rid);
                headers.emplace_back("X-RateLimit-Limit", "60");
                headers.emplace_back("X-RateLimit-Remaining", "0");
                headers.emplace_back("Retry-After", "1");
                session->httpReplay("{\"ok\":false,\"error\":\"rate_limited\"}",
                                    boost::beast::http::status::too_many_requests,
                                    headers);
                return;
            }
        }

        if (url.method == "OPTIONS" && url.target.rfind("/api/", 0) == 0)
        {
            session->httpReplay("", boost::beast::http::status::no_content, JsonHeaders(NextRequestId()));
            return;
        }
        if (url.target == "/healthz")
        {
            Health(session, url);
            return;
        }
        if (url.target == "/readyz")
        {
            Ready(session, url);
            return;
        }
        if (url.target == "/api/login")
        {
            Login(session, url);
            return;
        }
        if (url.target == "/api/register")
        {
            Register(session, url);
            return;
        }
        if (url.target == "/api/refresh")
        {
            Refresh(session, url);
            return;
        }
        if (url.target == "/api/logout")
        {
            Logout(session, url);
            return;
        }

        if (url.target.rfind("/downloads/", 0) == 0)
        {
            ServeDownload(session, url);
            return;
        }
        if (url.target.rfind("/api/clients", 0) == 0)
        {
            Proxy(session, url, "/internal/clients", "GET", "");
            return;
        }
        if (url.target.rfind("/api/app/update", 0) == 0)
        {
            Proxy(session, url, "/internal/app/update", "GET", "");
            return;
        }
        if (url.target.rfind("/api/files/share/", 0) == 0)
        {
            const auto query = url.target.find('?');
            const std::string pathOnly = query == std::string::npos ? url.target : url.target.substr(0, query);
            Proxy(session, url, pathOnly, "GET", "");
            return;
        }

        Claims claims;
        if (url.target.rfind("/api/", 0) == 0 && !Authenticate(url, claims))
        {
            const std::string rid = NextRequestId();
            Audit("", url.target, 401, cost_ms(),
                  url.requestIP.empty() ? "0.0.0.0" : url.requestIP, rid);
            session->httpReplay(R"({"ok":false,"error":"unauthorized"})",
                                boost::beast::http::status::unauthorized,
                                JsonHeaders(rid));
            return;
        }
        const std::string owner = claims.sub;

        if (url.target.rfind("/api/chat/mode", 0) == 0)
        {
            if (url.target.find("/approve") != std::string::npos)
            {
                Proxy(session, url, "/internal/chat/mode/approve", "POST", owner);
                return;
            }
            Proxy(session, url, "/internal/chat/mode", url.method == "GET" ? "GET" : "POST", owner);
            return;
        }
        if (url.target.rfind("/api/chat/stream", 0) == 0)
        {
            if (url.method == "POST")
                Proxy(session, url, "/internal/chat/stream", "POST", owner);
            else
                Proxy(session, url, url.target, "GET", owner);
            return;
        }
        if (url.target.rfind("/api/chat", 0) == 0)
        {
            Proxy(session, url, "/internal/chat", "POST", owner);
            return;
        }
        if (url.target.rfind("/api/history", 0) == 0)
        {
            Proxy(session, url, "/internal/history", "GET", owner);
            return;
        }
        if (url.target == "/api/topic" || url.target.rfind("/api/topic?", 0) == 0)
        {
            Proxy(session, url, "/internal/topic", "POST", owner);
            return;
        }
        if (url.target.rfind("/api/messages/", 0) == 0 && url.target.find("/recall") != std::string::npos)
        {
            Proxy(session, url, "/internal/recall", "POST", owner);
            return;
        }
        if (url.target == "/api/read" || url.target.rfind("/api/read?", 0) == 0)
        {
            Proxy(session, url, "/internal/read", "POST", owner);
            return;
        }
        if (url.target.rfind("/api/state", 0) == 0)
        {
            Proxy(session, url, "/internal/state", "GET", owner);
            return;
        }
        if (url.target.rfind("/api/cron", 0) == 0)
        {
            if (url.method == "GET")
            {
                Proxy(session, url, "/api/cron", "GET", owner);
                return;
            }
            if (url.method == "POST")
            {
                const bool run = url.target.find("/run") != std::string::npos;
                Proxy(session, url, run ? url.target : "/api/cron", "POST", owner);
                return;
            }
            if (url.method == "PATCH")
            {
                Proxy(session, url, url.target, "PATCH", owner);
                return;
            }
            if (url.method == "DELETE")
            {
                Proxy(session, url, url.target, "DELETE", owner);
                return;
            }
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }
        if (url.target.rfind("/api/diary", 0) == 0)
        {
            Proxy(session, url, "/internal/diary", "GET", owner);
            return;
        }
        if (url.target.rfind("/api/shelf", 0) == 0)
        {
            Proxy(session, url, "/internal/shelf", "GET", owner);
            return;
        }
        // 网关显式路由：未登记路径不转发，避免通用 /api/* 绕过网关路由表
        if (url.target.rfind("/api/", 0) == 0)
        {
            const auto query = url.target.find('?');
            const std::string pathOnly = query == std::string::npos ? url.target : url.target.substr(0, query);
            if (AllowedApiRoute(url.method, pathOnly))
            {
                Proxy(session, url, pathOnly, url.method, owner);
                return;
            }
            session->httpReplay("{\"ok\":false,\"error\":\"route_not_found\"}",
                                boost::beast::http::status::not_found,
                                JsonHeaders(NextRequestId()));
            return;
        }
        NotFound(session, url);
    }

    void Router::Health(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                        const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "GET")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }
        boost::json::object body;
        body["ok"] = true;
        body["service"] = "hoshinoumi-gateway";
        body["version"] = "26.4.0";
        session->httpReplay(boost::json::serialize(body),
                            boost::beast::http::status::ok,
                            JsonHeaders(NextRequestId()));
    }

    void Router::StartProbe(bool fullCycle)
    {
        if (probe_->running.exchange(true))
        {
            return;  // 已有探测在跑，别叠加线程
        }

        const int maxAttempts = fullCycle ? cfg_.startupMaxAttempts : 1;
        const int intervalSec = cfg_.startupRetryIntervalSec;
        auto probe = probe_;
        BackendClient backend = backend_;
        std::thread([probe, backend, maxAttempts, intervalSec, fullCycle]()
                    {
                        for (int attempt = 1; attempt <= maxAttempts; ++attempt)
                        {
                            std::string detail;
                            const bool ok = backend.CheckHealth(detail);
                            if (ok)
                            {
                                probe->ready = true;
                                Utils::Out::outMsg("[网关] 后端探测成功，/readyz 可用");
                                break;
                            }
                            Utils::Out::outErr("[网关] 后端探测 " + std::to_string(attempt) +
                                               "/" + std::to_string(maxAttempts) +
                                               " 失败: " + detail);
                            if (attempt < maxAttempts)
                            {
                                std::this_thread::sleep_for(
                                    std::chrono::seconds(intervalSec));
                            }
                        }
                        if (!probe->ready.load())
                        {
                            probe->ready = false;
                            if (fullCycle)
                            {
                                Utils::Out::outErr("[网关] 启动等待结束，后端仍未就绪；"
                                                   "网关保持运行，/readyz 返回 503");
                            }
                        }
                        probe->running = false;
                    })
            .detach();
    }

    void Router::Ready(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                       const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "GET")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }

        // v20.6：启动等待期间不阻塞 IO 线程，先回 503；后续请求再触发一次探测
        if (cfg_.startupWait && !probe_->ready.load())
        {
            StartProbe(false);
            boost::json::object body;
            body["ok"] = false;
            body["backend"] = probe_->running.load() ? "starting" : "not_ready";
            session->httpReplay(boost::json::serialize(body),
                                boost::beast::http::status::service_unavailable,
                                JsonHeaders(NextRequestId()));
            return;
        }

        const auto seq = url.seq;
        const std::string requestId = NextRequestId();
        BackendClient backend = backend_;
        auto probe = probe_;
        std::thread([session, seq, backend, requestId, probe]()
                    {
                        std::string detail;
                        const bool ok = backend.CheckHealth(detail);
                        probe->ready = ok;
                        boost::json::object body;
                        body["ok"] = ok;
                        body["backend"] = detail;
                        const auto status = ok ? boost::beast::http::status::ok
                                               : boost::beast::http::status::service_unavailable;
                        session->httpAsyncReplay(seq, boost::json::serialize(body), status,
                                                 JsonHeaders(requestId));
                    })
            .detach();
    }

    void Router::Audit(const std::string& owner, const std::string& path, int status,
                       long long costMs, const std::string& ip, const std::string& requestId)
    {
        BackendClient backend = backend_;
        std::thread([backend, owner, path, status, costMs, ip, requestId]()
                    {
                        boost::json::object body;
                        body["owner"] = owner;
                        body["path"] = path;
                        body["status"] = status;
                        body["cost_ms"] = costMs;
                        body["ip"] = ip;
                        body["request_id"] = requestId;
                        backend.Request("POST", "/internal/audit", boost::json::serialize(body), "");
                    })
            .detach();
    }

    void Router::Register(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                          const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "POST")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }
        const auto result = backend_.Request("POST", "/internal/auth/register", url.body, "");
        const std::string rid = NextRequestId();
        Audit("", url.target, result.ok ? 200 : (result.status ? result.status : 503),
              0, url.requestIP.empty() ? "0.0.0.0" : url.requestIP, rid);
        if (result.ok)
        {
            session->httpReplay(result.body, boost::beast::http::status::ok, JsonHeaders(rid));
        }
        else
        {
            session->httpReplay(result.body.empty()
                                    ? "{\"ok\":false,\"error\":\"register_failed\"}"
                                    : result.body,
                                result.status >= 400 && result.status < 600
                                    ? static_cast<boost::beast::http::status>(result.status)
                                    : boost::beast::http::status::service_unavailable,
                                JsonHeaders(rid));
        }
    }

    void Router::Login(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                       const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "POST")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }
        if (cfg_.ownerSecret.empty())
        {
            session->httpReplay("{\"ok\":false,\"error\":\"owner_secret_not_configured\"}",
                                boost::beast::http::status::service_unavailable,
                                JsonHeaders(NextRequestId()));
            return;
        }

        const std::string ip = url.requestIP.empty() ? "0.0.0.0" : url.requestIP;
        {
            std::lock_guard<std::mutex> lock(loginMutex_);
            const auto it = loginStates_.find(ip);
            const auto now = std::chrono::steady_clock::now();
            if (it != loginStates_.end() && it->second.lockedUntil > now)
            {
                const auto retry = std::chrono::duration_cast<std::chrono::seconds>(
                    it->second.lockedUntil - now).count();
                boost::json::object body;
                body["ok"] = false;
                body["error"] = "too_many_attempts";
                body["retry_after"] = retry;
                session->httpReplay(boost::json::serialize(body),
                                    boost::beast::http::status::too_many_requests,
                                    JsonHeaders(NextRequestId()));
                return;
            }
        }

        std::string secret;
        std::string userId;
        std::string password;
        std::string setupCode;
        std::string device = HeaderValue(url.headers, "x-device-id");
        try
        {
            const auto parsed = boost::json::parse(url.body);
            if (!parsed.is_object())
            {
                throw std::runtime_error("body");
            }
            const auto& obj = parsed.as_object();
            if (obj.contains("secret"))
            {
                secret = std::string(obj.at("secret").as_string());
            }
            if (obj.contains("user_id"))
            {
                userId = std::string(obj.at("user_id").as_string());
            }
            if (obj.contains("password"))
            {
                password = std::string(obj.at("password").as_string());
            }
            if (obj.contains("setup_code"))
            {
                setupCode = std::string(obj.at("setup_code").as_string());
            }
            if (device.empty() && obj.contains("device_id"))
            {
                device = std::string(obj.at("device_id").as_string());
            }
        }
        catch (const std::exception&)
        {
            session->httpReplay("{\"ok\":false,\"error\":\"invalid_json\"}",
                                boost::beast::http::status::bad_request,
                                JsonHeaders(NextRequestId()));
            return;
        }

        device = Trim(device);
        if (device.size() < 8 || device.size() > 128)
        {
            session->httpReplay("{\"ok\":false,\"error\":\"device_required\"}",
                                boost::beast::http::status::bad_request,
                                JsonHeaders(NextRequestId()));
            return;
        }

        if (!userId.empty())
        {
            boost::json::object req;
            req["user_id"] = userId;
            req["password"] = password;
            req["setup_code"] = setupCode;
            const auto result = backend_.Request("POST", "/internal/auth/verify",
                                                 boost::json::serialize(req), "");
            if (!result.ok)
            {
                Audit("", url.target, result.status ? result.status : 401, 0, ip, NextRequestId());
                auto status = (result.status >= 400 && result.status < 600)
                                  ? static_cast<boost::beast::http::status>(result.status)
                                  : boost::beast::http::status::unauthorized;
                session->httpReplay(result.body.empty()
                                        ? "{\"ok\":false,\"error\":\"invalid_credentials\"}"
                                        : result.body,
                                    status, JsonHeaders(NextRequestId()));
                return;
            }
            try
            {
                const auto parsed = boost::json::parse(result.body);
                const auto& data = parsed.as_object().at("data").as_object();
                const std::string sub = std::string(data.at("user_id").as_string());
                const std::string role = std::string(data.at("role").as_string());
                const auto bind = BindDevice(device, sub);
                if (bind.conflict)
                {
                    Audit(sub, url.target, 409, 0, ip, NextRequestId());
                    session->httpReplay("{\"ok\":false,\"error\":\"device_in_use\"}",
                                        boost::beast::http::status::conflict,
                                        JsonHeaders(NextRequestId()));
                    return;
                }
                boost::json::object tokens;
                tokens["access"] = auth_.IssueAccess(sub, role, bind.sid, device);
                tokens["refresh"] = auth_.IssueRefresh(sub, role, bind.sid, device);
                tokens["token_type"] = "Bearer";
                tokens["expires_in"] = auth_.AccessTtl();
                tokens["user_id"] = sub;
                tokens["role"] = role;
                boost::json::object body;
                body["ok"] = true;
                body["data"] = tokens;
                Audit(sub, url.target, 200, 0, ip, NextRequestId());
                session->httpReplay(boost::json::serialize(body),
                                    boost::beast::http::status::ok,
                                    JsonHeaders(NextRequestId()));
                return;
            }
            catch (const std::exception&)
            {
                session->httpReplay("{\"ok\":false,\"error\":\"auth_failed\"}",
                                    boost::beast::http::status::bad_gateway,
                                    JsonHeaders(NextRequestId()));
                return;
            }
        }

        if (!auth_.CheckSecret(secret))
        {
            bool locked = false;
            {
                std::lock_guard<std::mutex> lock(loginMutex_);
                auto& st = loginStates_[ip];
                ++st.failures;
                if (st.failures >= 3)
                {
                    st.lockedUntil = std::chrono::steady_clock::now() +
                                     std::chrono::minutes(5);
                    locked = true;
                }
            }
            if (locked)
            {
                Utils::Out::outErr("[网关] 登录失败 3 次，IP " + ip + " 锁定 5 分钟");
            }
            Audit("", url.target, 401, 0, ip, NextRequestId());
            session->httpReplay("{\"ok\":false,\"error\":\"invalid_secret\"}",
                                boost::beast::http::status::unauthorized,
                                JsonHeaders(NextRequestId()));
            return;
        }

        {
            std::lock_guard<std::mutex> lock(loginMutex_);
            loginStates_.erase(ip);
        }

        try
        {
            std::string ownerSub = "__owner__";
            try
            {
                const auto owner = backend_.Request("GET", "/internal/auth/owner", "", "");
                if (owner.ok)
                {
                    const auto parsed = boost::json::parse(owner.body);
                    ownerSub = std::string(
                        parsed.as_object().at("data").as_object().at("user_id").as_string());
                }
            }
            catch (const std::exception&)
            {
            }
            const auto bind = BindDevice(device, ownerSub);
            if (bind.conflict)
            {
                Audit(ownerSub, url.target, 409, 0, ip, NextRequestId());
                session->httpReplay("{\"ok\":false,\"error\":\"device_in_use\"}",
                                    boost::beast::http::status::conflict,
                                    JsonHeaders(NextRequestId()));
                return;
            }
            boost::json::object data;
            data["access"] = auth_.IssueAccess(ownerSub, "owner", bind.sid, device);
            data["refresh"] = auth_.IssueRefresh(ownerSub, "owner", bind.sid, device);
            data["token_type"] = "Bearer";
            data["expires_in"] = auth_.AccessTtl();
            data["user_id"] = ownerSub;
            data["role"] = "owner";
            boost::json::object body;
            body["ok"] = true;
            body["data"] = data;
            Audit(ownerSub, url.target, 200, 0, ip, NextRequestId());
            session->httpReplay(boost::json::serialize(body),
                                boost::beast::http::status::ok,
                                JsonHeaders(NextRequestId()));
        }
        catch (const std::exception& e)
        {
            Utils::Out::outErr(std::string("[网关] 签发 token 失败: ") + e.what());
            session->httpReplay("{\"ok\":false,\"error\":\"token_issue_failed\"}",
                                boost::beast::http::status::internal_server_error,
                                JsonHeaders(NextRequestId()));
        }
    }

    void Router::Refresh(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                         const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "POST")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }

        std::string token = Auth::Bearer(url.headers);
        if (token.empty())
        {
            try
            {
                const auto parsed = boost::json::parse(url.body);
                if (parsed.is_object())
                {
                    token = std::string(parsed.as_object().at("refresh").as_string());
                }
            }
            catch (const std::exception&)
            {
            }
        }

        Claims claims;
        if (!auth_.Verify(token, "refresh", claims))
        {
            Audit("", url.target, 401, 0,
                  url.requestIP.empty() ? "0.0.0.0" : url.requestIP, NextRequestId());
            session->httpReplay("{\"ok\":false,\"error\":\"invalid_refresh\"}",
                                boost::beast::http::status::unauthorized,
                                JsonHeaders(NextRequestId()));
            return;
        }

        if (!SessionActive(claims.device, claims.sid))
        {
            session->httpReplay("{\"ok\":false,\"error\":\"device_session_required\"}",
                                boost::beast::http::status::unauthorized,
                                JsonHeaders(NextRequestId()));
            return;
        }

        try
        {
            boost::json::object data;
            data["access"] = auth_.IssueAccess(claims.sub, claims.role, claims.sid, claims.device);
            data["refresh"] = auth_.IssueRefresh(claims.sub, claims.role, claims.sid, claims.device);
            data["token_type"] = "Bearer";
            data["expires_in"] = auth_.AccessTtl();
            data["user_id"] = claims.sub;
            data["role"] = claims.role;
            boost::json::object body;
            body["ok"] = true;
            body["data"] = data;
            Audit(claims.sub, url.target, 200, 0,
                  url.requestIP.empty() ? "0.0.0.0" : url.requestIP, NextRequestId());
            session->httpReplay(boost::json::serialize(body),
                                boost::beast::http::status::ok,
                                JsonHeaders(NextRequestId()));
        }
        catch (const std::exception& e)
        {
            Utils::Out::outErr(std::string("[网关] 刷新 token 失败: ") + e.what());
            session->httpReplay("{\"ok\":false,\"error\":\"token_issue_failed\"}",
                                boost::beast::http::status::internal_server_error,
                                JsonHeaders(NextRequestId()));
        }
    }

    void Router::Logout(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                        const Net::Server::HttpServer::Url& url)
    {
        if (url.method != "POST")
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }
        Claims claims;
        const std::string token = Auth::Bearer(url.headers);
        if (!auth_.Verify(token, "access", claims) || claims.sid.empty() || claims.device.empty())
        {
            session->httpReplay("{\"ok\":false,\"error\":\"unauthorized\"}",
                                boost::beast::http::status::unauthorized,
                                JsonHeaders(NextRequestId()));
            return;
        }
        RevokeDevice(claims.device, claims.sid);
        session->httpReplay("{\"ok\":true}", boost::beast::http::status::ok,
                            JsonHeaders(NextRequestId()));
    }

    bool Router::Authenticate(const Net::Server::HttpServer::Url& url, Claims& claims)
    {
        const std::string token = Auth::Bearer(url.headers);
        if (!auth_.Verify(token, "access", claims)) return false;
        if (claims.sid.empty() || claims.device.empty()) return false;
        const std::string headerDevice = HeaderValue(url.headers, "x-device-id");
        if (!headerDevice.empty() && headerDevice != claims.device) return false;
        return SessionActive(claims.device, claims.sid);
    }

    void Router::Proxy(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                       const Net::Server::HttpServer::Url& url,
                       const std::string& backendPath, const std::string& method,
                       const std::string& owner)
    {
        if (url.method != method)
        {
            session->httpReplay("{\"ok\":false,\"error\":\"method_not_allowed\"}",
                                boost::beast::http::status::method_not_allowed,
                                JsonHeaders(NextRequestId()));
            return;
        }

        std::string path = backendPath;
        const auto query = url.target.find('?');
        if (query != std::string::npos)
        {
            path += url.target.substr(query);  // query 原样带过去，path 部分由路由决定
        }

        const auto seq = url.seq;
        const std::string requestId = NextRequestId();
        const std::string body = url.body;
        const std::string ip = url.requestIP.empty() ? "0.0.0.0" : url.requestIP;
        const std::string clientPath = url.target;
        const auto started = std::chrono::steady_clock::now();
        BackendClient backend = backend_;
        std::thread([session, seq, backend, path, method, body, owner, requestId, ip, started, clientPath]()
                    {
                        const auto result = backend.Request(method, path, body, owner);
                        boost::json::object out;
                        boost::beast::http::status status = boost::beast::http::status::ok;
                        auto audit = [&](int code)
                        {
                            boost::json::object entry;
                            entry["owner"] = owner;
                            entry["path"] = clientPath;
                            entry["status"] = code;
                            entry["cost_ms"] = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - started).count();
                            entry["ip"] = ip;
                            entry["request_id"] = requestId;
                            backend.Request("POST", "/internal/audit",
                                            boost::json::serialize(entry), "");
                        };
                        if (result.ok)
                        {
                            audit(result.status ? static_cast<int>(result.status) : 200);
                            session->httpAsyncReplay(seq, result.body.empty() ? "{}" : result.body,
                                                     boost::beast::http::status::ok,
                                                     JsonHeaders(requestId));
                            return;
                        }
                        else
                        {
                            out["ok"] = false;
                            out["error"] = result.error;
                            if (result.status == 0)
                            {
                                status = boost::beast::http::status::service_unavailable;
                            }
                            else
                            {
                                status = (result.status >= 400 && result.status < 600)
                                             ? static_cast<boost::beast::http::status>(result.status)
                                             : boost::beast::http::status::bad_gateway;
                            }
                            audit(static_cast<int>(status));
                            session->httpAsyncReplay(seq,
                                                     result.body.empty() ? boost::json::serialize(out) : result.body,
                                                     status, JsonHeaders(requestId));
                            return;
                        }
                        audit(static_cast<int>(status));
                        session->httpAsyncReplay(seq, boost::json::serialize(out), status,
                                                 JsonHeaders(requestId));
                    })
            .detach();
    }

    void Router::NotFound(const std::shared_ptr<Net::Server::HttpServer::HttpSession>& session,
                          const Net::Server::HttpServer::Url& url)
    {
        boost::json::object body;
        body["ok"] = false;
        body["error"] = "not_found";
        body["path"] = url.target;
        session->httpReplay(boost::json::serialize(body),
                            boost::beast::http::status::not_found,
                            JsonHeaders(NextRequestId()));
    }
} // namespace Gateway





