#pragma once
#include <boost/asio.hpp>
#include <memory>
class ProtoServer {
public:
    ProtoServer(boost::asio::io_context& io, unsigned short port);
    void start();
private:
    void accept();
    void readFrame(std::shared_ptr<boost::asio::ip::tcp::socket> sock);
    boost::asio::io_context& io_;
    unsigned short port_;
    boost::asio::ip::tcp::acceptor acceptor_;
};
