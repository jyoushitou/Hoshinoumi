#include "proto_client.h"
#include "nao/v1/client_v1.pb.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QHostAddress>
#include <QtEndian>
#include <QUuid>
#include <google/protobuf/util/json_util.h>
#include "Utils.h"

ProtoClient::ProtoClient(QObject *parent) : QObject(parent) {
    connect(&socket_, &QTcpSocket::connected, this, [this] {
        Utils::Out::outMsg("[proto] tcp connected"); Utils::Out::flush();
        awaitingPong_ = false;
        sendFrame(0, QByteArrayLiteral("nao-proto-qt"));
        connectTimeout_.start(3000);
    });
    connect(&socket_, &QTcpSocket::readyRead, this, &ProtoClient::processBuffer);
    connect(&socket_, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        fail(socket_.errorString());
    });
    connect(&socket_, &QTcpSocket::disconnected, this, [this] {
        if (!failing_)
            fail(QStringLiteral("proto socket disconnected"));
    });
    heartbeat_.setInterval(5000);
    connect(&heartbeat_, &QTimer::timeout, this, &ProtoClient::sendPing);
    heartbeat_.start();
    connectTimeout_.setSingleShot(true);
    connect(&connectTimeout_, &QTimer::timeout, this, [this] {
        if (!ready_)
            fail(QStringLiteral("proto connect timeout"));
    });
}
ProtoClient::~ProtoClient() {
    failing_ = true;
    heartbeat_.stop();
    connectTimeout_.stop();
    socket_.abort();
}
void ProtoClient::connectTo(const QString &host, quint16 port) {
    ready_ = false;
    awaitingPong_ = false;
    failing_ = false;
    buffer_.clear();
    connectTimeout_.stop();
    socket_.abort();
    Utils::Out::outMsg("[proto] connect attempt " + host.toStdString() + ":" + std::to_string(port));
    socket_.connectToHost(host, port);
}
void ProtoClient::sendFrame(quint64 msgId, const QByteArray &body) {
    if (socket_.state() != QAbstractSocket::ConnectedState)
        return;
    QByteArray frame(12, 0);
    qToBigEndian<quint64>(msgId, frame.data());
    qToBigEndian<quint32>(static_cast<quint32>(body.size()), frame.data() + 8);
    socket_.write(frame);
    socket_.write(body);
}
void ProtoClient::processBuffer() {
    buffer_ += socket_.readAll();
    while (buffer_.size() >= 12) {
        const quint64 msgId = qFromBigEndian<quint64>(buffer_.constData());
        const quint32 len = qFromBigEndian<quint32>(buffer_.constData() + 8);
        if (len > 1024 * 1024) { fail(QStringLiteral("proto frame too large")); return; }
        if (buffer_.size() < 12 + static_cast<int>(len))
            return;
        const QByteArray body = buffer_.mid(12, len);
        buffer_.remove(0, 12 + len);
        nao::v1::ClientResponse resp;
        if (!resp.ParseFromString(body.toStdString())) {
            Utils::Out::outMsg("[proto] parse failed len=" + std::to_string(body.size()));
            continue;
        }
        awaitingPong_ = false;
        Utils::Out::outMsg("[proto] recv " + resp.request_id() + " status=" + std::to_string(resp.status()));
        if (resp.request_id() == "__ready__") {
            connectTimeout_.stop();
            const bool wasReady = ready_;
            ready_ = true;
            for (const auto &item : queued_)
                sendFrame(1000, item.second);
            queued_.clear();
            Utils::Out::outMsg("[proto] ready"); Utils::Out::flush();
            if (!wasReady)
                emit connected();
            continue;
        }
        std::string data;
        if (resp.data().ByteSize())
            google::protobuf::util::MessageToJsonString(resp.data(), &data);
        emit response(QString::fromStdString(resp.request_id()), resp.status(),
                      QString::fromStdString(resp.error()), QString::fromStdString(data));
    }
}
void ProtoClient::sendPing() {
    if (!ready_ || socket_.state() != QAbstractSocket::ConnectedState)
        return;
    Utils::Out::outMsg("[proto] heartbeat");
    awaitingPong_ = true;
    sendFrame(0, QByteArrayLiteral("ping"));
    QTimer::singleShot(4000, this, [this] {
        if (!awaitingPong_)
            return;
        awaitingPong_ = false;
        Utils::Out::outMsg("[proto] heartbeat timeout");
        fail(QStringLiteral("proto heartbeat timeout"));
    });
}
void ProtoClient::fail(const QString &error) {
    if (failing_)
        return;
    failing_ = true;
    ready_ = false;
    awaitingPong_ = false;
    connectTimeout_.stop();
    socket_.abort();
    Utils::Out::outMsg("[proto] failed: " + error.toStdString()); Utils::Out::flush();
    emit disconnected(error);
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
    if (!paramsJson.isEmpty())
        google::protobuf::util::JsonStringToMessage(paramsJson.toStdString(), req.mutable_params());
    const QByteArray body = QByteArray::fromStdString(req.SerializeAsString());
    if (!ready_) {
        queued_.append({id, body});
        return id;
    }
    sendFrame(1000, body);
    return id;
}
QString ProtoClient::login(const QString &user, const QString &password, const QString &device) {
    QJsonObject p;
    p[QStringLiteral("user_id")] = user;
    p[QStringLiteral("password")] = password;
    p[QStringLiteral("device_id")] = device;
    return request(QStringLiteral("/api/login"), QStringLiteral("POST"), {}, device,
                   QString::fromUtf8(QJsonDocument(p).toJson(QJsonDocument::Compact)));
}
