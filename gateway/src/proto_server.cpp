#include "proto_server.h"
#include "nao/v1/client_v1.pb.h"
#include <array>
#include <cstdint>
#include <vector>
ProtoServer::ProtoServer(boost::asio::io_context& io, unsigned short port)
    : io_(io), port_(port), acceptor_(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)) {}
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
        boost::asio::async_read(*sock, boost::asio::buffer(*body), [sock, body](auto ec2, size_t) {
            if (ec2) return;
            nao::v1::ClientRequest req;
            if (!req.ParseFromString(*body)) return;
            nao::v1::ClientResponse resp;
            resp.set_request_id(req.request_id());
            resp.set_status(501);
            resp.set_error("proto_route_not_implemented");
            std::string out = resp.SerializeAsString();
            std::uint32_t n = static_cast<std::uint32_t>(out.size());
            std::array<unsigned char, 12> h{};
            for (int i = 0; i < 8; ++i) h[i] = static_cast<unsigned char>((1000ULL >> ((7 - i) * 8)) & 0xff);
            h[8] = static_cast<unsigned char>((n >> 24) & 0xff); h[9] = static_cast<unsigned char>((n >> 16) & 0xff);
            h[10] = static_cast<unsigned char>((n >> 8) & 0xff); h[11] = static_cast<unsigned char>(n & 0xff);
            boost::asio::async_write(*sock, boost::asio::buffer(h), [sock, out](auto, size_t) {
                boost::asio::async_write(*sock, boost::asio::buffer(out), [sock](auto, size_t) {});
            });
        });
    });
}
