#pragma once
#include <boost/asio.hpp>
#include <memory>
#include "config.h"
#include "backend.h"
#include "auth.h"
class ProtoServer {
public:
    ProtoServer(boost::asio::io_context& io, unsigned short port, Gateway::Config cfg);
    void start();
private:
    void accept();
    void readFrame(std::shared_ptr<boost::asio::ip::tcp::socket> sock);
    boost::asio::io_context& io_;
    unsigned short port_;
    Gateway::Config cfg_;
    Gateway::BackendClient backend_;
    Gateway::Auth auth_;
    boost::asio::ip::tcp::acceptor acceptor_;
};
