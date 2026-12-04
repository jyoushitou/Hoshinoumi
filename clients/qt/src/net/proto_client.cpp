#include "proto_client.h"
#include "nao/v1/client_v1.pb.h"
#include <QMetaObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QUuid>
#include <google/protobuf/util/json_util.h>
#include <NetClient.h>
#include "Utils.h"

struct ProtoClient::Impl {
    std::shared_ptr<Net::Client::Client> client;
    QPointer<ProtoClient> owner;
    bool ready = false;
    bool awaitingPong = false;
    std::vector<std::pair<QString, std::string>> queued;
    std::vector<std::shared_ptr<Net::Client::Client>> retired;
};

ProtoClient::ProtoClient(QObject *parent) : QObject(parent), impl_(std::make_shared<Impl>()), guard_(boost::asio::make_work_guard(io_)) {
    impl_->owner = this;
    ioThread_ = std::thread([this] { ioRunning_ = true; io_.run(); ioRunning_ = false; });
    heartbeat_.setInterval(5000);
    connect(&heartbeat_, &QTimer::timeout, this, [this] {
        if (!impl_->ready || !impl_->client) return;
        Utils::Out::outMsg("[proto] heartbeat tick");
        impl_->awaitingPong = true;
        if (!impl_->client->toSend(0, "ping")) {
            impl_->awaitingPong = false;
            Utils::Out::outMsg("[proto] heartbeat send failed");
            emit disconnected(QStringLiteral("proto socket closed"));
            return;
        }
        QTimer::singleShot(4000, this, [this] {
            if (!impl_->awaitingPong) return;
            impl_->awaitingPong = false;
            Utils::Out::outMsg("[proto] heartbeat timeout");
            Utils::Out::flush();
            emit disconnected(QStringLiteral("proto heartbeat timeout"));
        });
    });
    heartbeat_.start();
}
ProtoClient::~ProtoClient() {
    guard_.reset();
    if (impl_->client) impl_->client->stop();
    io_.stop();
    if (ioThread_.joinable()) ioThread_.join();
}
void ProtoClient::connectTo(const QString &host, quint16 port) {
    impl_->ready = false;
    impl_->awaitingPong = false;
    auto hf = std::make_unique<Net::Client::HandleFunction>(
        [impl = impl_](unsigned long long, std::string body) {
            Utils::Out::outMsg("[proto] recv len=" + std::to_string(body.size()));
            impl->awaitingPong = false;
            nao::v1::ClientResponse r;
            if (!r.ParseFromString(body)) {
                Utils::Out::outMsg("[proto] parse failed len=" + std::to_string(body.size()));
                return;
            }
            Utils::Out::outMsg("[proto] response " + r.request_id() + " status=" + std::to_string(r.status()));
            if (r.request_id() == "__ready__") {
                QMetaObject::invokeMethod(impl->owner.data(), [impl]() {
                    const bool first = !impl->ready;
                    impl->ready = true;
                    for (auto &item : impl->queued)
                    {
                        if (impl->client) impl->client->toSend(1000, item.second);
                        Utils::Out::outMsg("[proto] flush queued " + item.first.toStdString());
                    }
                    impl->queued.clear();
                    if (first && impl->owner) emit impl->owner->connected();
                }, Qt::QueuedConnection);
                return;
            }
            std::string data;
            if (r.data().ByteSize()) google::protobuf::util::MessageToJsonString(r.data(), &data);
            QMetaObject::invokeMethod(impl->owner.data(), [impl, id = QString::fromStdString(r.request_id()), st = r.status(), err = QString::fromStdString(r.error()), data]() {
                if (impl->owner) emit impl->owner->response(id, st, err, QString::fromStdString(data));
            }, Qt::QueuedConnection);
        });
    auto cf = std::make_unique<Net::Client::CloseFunction>([impl = impl_](const boost::system::error_code &ec) {
        Utils::Out::outMsg("[proto] close callback: " + ec.message());
        QMetaObject::invokeMethod(impl->owner.data(), [impl, msg = QString::fromStdString(ec.message())]() {
            if (impl->owner) emit impl->owner->disconnected(msg);
        }, Qt::QueuedConnection);
    });
    if (impl_->client)
        impl_->retired.push_back(impl_->client);
    impl_->client = std::make_shared<Net::Client::Client>(io_, std::move(hf),
        Net::Client::HostPort{host.toStdString(), std::to_string(port)}, std::move(cf), 1024 * 1024);
    impl_->ready = false;
    impl_->client->setStartMessage("hoshinoumi-proto");
    impl_->client->Connect();
    Utils::Out::outMsg("[proto] connect issued");
    Utils::Out::flush();
    QTimer::singleShot(3000, this, [this] {
        if (!impl_->ready) {
            Utils::Out::outMsg("[proto] connect timeout");
            Utils::Out::flush();
            emit disconnected(QStringLiteral("proto connect timeout"));
        }
    });
}
QString ProtoClient::request(const QString &path, const QString &method, const QString &token,
                             const QString &device, const QString &paramsJson) {
    nao::v1::ClientRequest req;
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    req.set_request_id(id.toStdString());
    req.set_path(path.toStdString());
    req.set_http_method(method.toStdString());
    req.set_token(token.toStdString());
    req.set_device_id(device.toStdString());
    if (!paramsJson.isEmpty()) google::protobuf::util::JsonStringToMessage(paramsJson.toStdString(), req.mutable_params());
    std::string body = req.SerializeAsString();
    if (!impl_->ready) {
        impl_->queued.emplace_back(id, body);
        Utils::Out::outMsg("[proto] queue " + id.toStdString() + " " + path.toStdString());
        return id;
    }
    bool sent = impl_->client && impl_->client->toSend(1000, body);
    Utils::Out::outMsg("[proto] send " + id.toStdString() + " " + path.toStdString() + " sent=" + (sent ? "1" : "0"));
    if (!sent) return QString();
    return id;
}
QString ProtoClient::login(const QString &user, const QString &password, const QString &device) {
    QJsonObject p{{"user_id", user}, {"password", password}, {"device_id", device}};
    return request("/api/login", "POST", QString(), device, QJsonDocument(p).toJson(QJsonDocument::Compact));
}
