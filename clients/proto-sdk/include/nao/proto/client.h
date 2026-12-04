#pragma once
/// @file nao/proto/client.h
/// @brief 自研客户端 Proto SDK（C++17，不依赖 Qt）
/// @details 复用 CommonNet 12 字节帧；protobuf ClientRequest/ClientResponse；
///          request_id 关联；连接就绪前排队；同一连接多请求。
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <boost/asio/io_context.hpp>
#include <google/protobuf/util/json_util.h>

#include "nao/v1/client_v1.pb.h"
#include <NetClient.h>

namespace nao::proto
{
    using nao::v1::ClientRequest;
    using nao::v1::ClientResponse;

    class Client
    {
    public:
        using StateFn = std::function<void(bool connected, const std::string& error)>;
        using ReplyFn = std::function<void(const ClientResponse&)>;

        Client(boost::asio::io_context& io, std::string host, unsigned short port)
            : impl_(std::make_shared<Impl>(io, std::move(host), port)) {}

        ~Client() { stop(); }

        Client(const Client&) = delete;
        Client& operator=(const Client&) = delete;

        /// 建立连接；失败/断开通过 state 回调通知。
        void start()
        {
            auto impl = impl_;
            auto hf = std::make_unique<Net::Client::HandleFunction>(
                [impl](unsigned long long, std::string body)
                {
                    ClientResponse resp;
                    if (!resp.ParseFromString(body))
                        return;
                    if (resp.request_id() == "__ready__")
                    {
                        std::vector<std::pair<std::string, std::string>> queued;
                        {
                            std::lock_guard<std::mutex> lock(impl->mutex);
                            impl->ready = true;
                            queued.swap(impl->queue);
                        }
                        for (auto& item : queued)
                            if (impl->conn)
                                impl->conn->toSend(1000, item.second);
                        if (impl->state)
                            impl->state(true, {});
                        return;
                    }
                    ReplyFn cb;
                    {
                        std::lock_guard<std::mutex> lock(impl->mutex);
                        auto it = impl->pending.find(resp.request_id());
                        if (it != impl->pending.end())
                        {
                            cb = std::move(it->second);
                            impl->pending.erase(it);
                        }
                    }
                    if (cb)
                        cb(resp);
                });
            auto cf = std::make_unique<Net::Client::CloseFunction>(
                [impl](const boost::system::error_code& ec)
                {
                    {
                        std::lock_guard<std::mutex> lock(impl->mutex);
                        impl->ready = false;
                    }
                    if (impl->state)
                        impl->state(false, ec.message());
                });
            impl->conn = std::make_shared<Net::Client::Client>(
                impl->io, std::move(hf),
                Net::Client::HostPort{impl->host, std::to_string(impl->port)},
                std::move(cf), 1024 * 1024);
            impl->conn->setStartMessage("nao-proto-sdk");
            impl->conn->Connect();
        }

        void stop()
        {
            if (impl_->conn)
                impl_->conn->stop();
            std::lock_guard<std::mutex> lock(impl_->mutex);
            impl_->ready = false;
            impl_->pending.clear();
            impl_->queue.clear();
        }

        bool ready() const { return impl_->ready.load(); }

        /// 通用 JSON 请求：params 为 JSON object；token 登录时为空。
        std::string requestJson(const std::string& path, const std::string& method,
                                const std::string& token, const std::string& device,
                                const std::string& paramsJson, ReplyFn callback)
        {
            ClientRequest req;
            const std::string id = "sdk-" + std::to_string(++impl_->seq);
            req.set_request_id(id);
            req.set_path(path);
            req.set_http_method(method);
            req.set_token(token);
            req.set_device_id(device);
            if (!paramsJson.empty())
            {
                const auto status = google::protobuf::util::JsonStringToMessage(paramsJson, req.mutable_params());
                if (!status.ok())
                    return {};
            }
            std::string body = req.SerializeAsString();
            bool sendNow = false;
            {
                std::lock_guard<std::mutex> lock(impl_->mutex);
                if (callback)
                    impl_->pending[id] = std::move(callback);
                if (impl_->ready && impl_->conn)
                    sendNow = true;
                else
                    impl_->queue.emplace_back(id, body);
            }
            if (sendNow && impl_->conn)
                impl_->conn->toSend(1000, body);
            return id;
        }

        std::string login(const std::string& user, const std::string& password,
                          const std::string& device, ReplyFn callback)
        {
            const std::string params =
                "{\"user_id\":\"" + Escape(user) + "\",\"password\":\"" + Escape(password) +
                "\",\"device_id\":\"" + Escape(device) + "\"}";
            return requestJson("/api/login", "POST", {}, device, params, std::move(callback));
        }

        std::string ping(ReplyFn callback = {})
        {
            return requestJson("/readyz", "GET", {}, {}, {}, std::move(callback));
        }

        void setStateCallback(StateFn cb)
        {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            impl_->state = std::move(cb);
        }

    private:
        struct Impl
        {
            Impl(boost::asio::io_context& io_, std::string host_, unsigned short port_)
                : io(io_), host(std::move(host_)), port(port_) {}
            boost::asio::io_context& io;
            std::string host;
            unsigned short port;
            std::shared_ptr<Net::Client::Client> conn;
            std::atomic<bool> ready{false};
            std::atomic<std::uint64_t> seq{0};
            std::mutex mutex;
            std::map<std::string, ReplyFn> pending;
            std::vector<std::pair<std::string, std::string>> queue;
            StateFn state;
        };

        static std::string Escape(const std::string& value)
        {
            std::string out;
            for (char c : value)
            {
                switch (c)
                {
                    case '"': out += "\\\""; break;
                    case '\\': out += "\\\\"; break;
                    case '\n': out += "\\n"; break;
                    case '\r': out += "\\r"; break;
                    case '\t': out += "\\t"; break;
                    default: out += c;
                }
            }
            return out;
        }

        std::shared_ptr<Impl> impl_;
    };
} // namespace nao::proto
