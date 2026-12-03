#include "proto_server.h"
#include "nao/v1/client_v1.pb.h"
#include <array>
#include <cstdint>
#include <vector>
#include <cstdio>
static void SendResponse(std::shared_ptr<boost::asio::ip::tcp::socket> sock, const nao::v1::ClientResponse& resp) {
    auto out = std::make_shared<std::string>(resp.SerializeAsString());
    auto n = static_cast<std::uint32_t>(out->size());
    auto h = std::make_shared<std::array<unsigned char, 12>>();
    for (int i = 0; i < 8; ++i) h->at(i) = static_cast<unsigned char>((1000ULL >> ((7 - i) * 8)) & 0xff);
    h->at(8) = static_cast<unsigned char>((n >> 24) & 0xff); h->at(9) = static_cast<unsigned char>((n >> 16) & 0xff);
    h->at(10) = static_cast<unsigned char>((n >> 8) & 0xff); h->at(11) = static_cast<unsigned char>(n & 0xff);
    std::fprintf(stderr, "[proto] send bytes=%u\n", n); fflush(stderr);
    boost::asio::async_write(*sock, boost::asio::buffer(*h), [sock, h, out, n](auto ec, size_t) {
        std::fprintf(stderr, "[proto] header ec=%s bytes=%u\n", ec.message().c_str(), n); fflush(stderr);
        boost::asio::async_write(*sock, boost::asio::buffer(*out), [sock, out, n](auto ec2, size_t) {
            std::fprintf(stderr, "[proto] body ec=%s bytes=%u\n", ec2.message().c_str(), n); fflush(stderr);
        });
    });
}
#include <boost/json.hpp>
#include <google/protobuf/util/json_util.h>
ProtoServer::ProtoServer(boost::asio::io_context& io, unsigned short port, Gateway::Config cfg)
    : io_(io), port_(port), cfg_(cfg), backend_(cfg), auth_(cfg),
      acceptor_(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)) {}
void ProtoServer::start() { accept(); }
void ProtoServer::accept() {
    auto sock = std::make_shared<boost::asio::ip::tcp::socket>(io_);
    acceptor_.async_accept(*sock, [this, sock](auto ec) {
        if (!ec) readFrame(sock);
        accept();
    });
}
void ProtoServer::readFrame(std::shared_ptr<boost::asio::ip::tcp::socket> sock) {
    auto head = std::make_shared<std::array<unsigned char, 12>>();
    boost::asio::async_read(*sock, boost::asio::buffer(*head), [this, sock, head](auto ec, size_t) {
        if (ec) return;
        std::uint32_t len = (std::uint32_t(head->at(8)) << 24) | (std::uint32_t(head->at(9)) << 16) |
                            (std::uint32_t(head->at(10)) << 8) | head->at(11);
        if (len == 0 || len > 1024 * 1024) return;
        auto body = std::make_shared<std::string>(len, '\0');
        boost::asio::async_read(*sock, boost::asio::buffer(*body), [this, sock, body](auto ec2, size_t) {
            if (ec2) return;
            nao::v1::ClientRequest req;
            if (!req.ParseFromString(*body)) {
                nao::v1::ClientResponse ready;
                ready.set_request_id("__ready__");
                ready.set_status(200);
                SendResponse(sock, ready);
                readFrame(sock);
                return;
            }
            nao::v1::ClientResponse resp;
            resp.set_request_id(req.request_id());
            Gateway::Claims claims;
            const bool login = req.path() == "/api/login" || req.path() == "/api/refresh" || req.path() == "/api/register";
            if (!login && (req.token().empty() || !auth_.Verify(req.token(), "access", claims)))
            {
                resp.set_status(401); resp.set_error("unauthorized");
            }
            else if (login)
            {
                std::string json;
                if (req.params().ByteSize())
                    google::protobuf::util::MessageToJsonString(req.params(), &json);
                if (req.path() == "/api/register")
                {
                    auto r = backend_.Request("POST", "/internal/auth/register", json, "");
                    resp.set_status(static_cast<int>(r.status));
                    if (!r.ok) resp.set_error(r.body);
                    else google::protobuf::util::JsonStringToMessage(r.body, resp.mutable_data());
                }
                else if (req.path() == "/api/login")
                {
                    auto r = backend_.Request("POST", "/internal/auth/verify", json, "");
                    if (!r.ok)
                    {
                        resp.set_status(static_cast<int>(r.status ? r.status : 401));
                        resp.set_error(r.body.empty() ? "invalid_credentials" : r.body);
                    }
                    else
                    {
                        auto parsed = boost::json::parse(r.body);
                        auto data = parsed.as_object().at("data").as_object();
                        std::string sub = std::string(data.at("user_id").as_string());
                        std::string role = std::string(data.at("role").as_string());
                        std::string dev = req.device_id();
                        boost::json::object out;
                        out["ok"] = true;
                        boost::json::object tokens;
                        tokens["access"] = auth_.IssueAccess(sub, role, dev, dev);
                        tokens["refresh"] = auth_.IssueRefresh(sub, role, dev, dev);
                        tokens["token_type"] = "Bearer";
                        tokens["expires_in"] = auth_.AccessTtl();
                        tokens["user_id"] = sub;
                        tokens["role"] = role;
                        out["data"] = tokens;
                        resp.set_status(200);
                        google::protobuf::util::JsonStringToMessage(boost::json::serialize(out), resp.mutable_data());
                    }
                }
                else
                {
                    Gateway::Claims rc;
                    if (!auth_.Verify(req.token(), "refresh", rc))
                    {
                        resp.set_status(401); resp.set_error("invalid_refresh_token");
                    }
                    else
                    {
                        boost::json::object out;
                        out["ok"] = true;
                        boost::json::object tokens;
                        tokens["access"] = auth_.IssueAccess(rc.sub, rc.role, rc.sid, rc.device);
                        out["data"] = tokens;
                        resp.set_status(200);
                        google::protobuf::util::JsonStringToMessage(boost::json::serialize(out), resp.mutable_data());
                    }
                }
            }
            else
            {
                std::string json;
                if (req.params().ByteSize())
                    google::protobuf::util::MessageToJsonString(req.params(), &json);
                std::string path = req.path();
                if (path.rfind("/api/", 0) == 0) path = "/internal/" + path.substr(5);
                if (!req.query().empty())
                {
                    path += "?";
                    bool first = true;
                    for (const auto& kv : req.query())
                    {
                        if (!first) path += "&";
                        first = false;
                        path += kv.first + "=" + kv.second;
                    }
                }
                auto r = backend_.Request(req.http_method().empty() ? "POST" : req.http_method(), path, json, claims.sub);
                resp.set_status(static_cast<int>(r.status));
                if (!r.ok) resp.set_error(r.error.empty() ? r.body : r.error);
                else if (!r.body.empty())
                    google::protobuf::util::JsonStringToMessage(r.body, resp.mutable_data());
            }
            SendResponse(sock, resp);
            readFrame(sock);
        });
    });
}
