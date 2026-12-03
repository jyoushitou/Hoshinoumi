#include "transport_router.h"
#include "proto_client.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QTimer>
#include "Utils.h"

TransportRouter::TransportRouter(ProtoClient *proto, QNetworkAccessManager *http, QObject *parent)
    : QObject(parent), proto_(proto), http_(http) {
    if (proto_) {
        connect(proto_, &ProtoClient::response, this,
                [this](const QString &id, int status, const QString &error, const QString &json) {
            if (pending_.contains(id)) finish(id, status, error, json, QStringLiteral("Proto"));
        });
    }
}
void TransportRouter::setHttpBase(const QString &base) { base_ = base; }
QString TransportRouter::request(const QString &feature, const QString &path, const QString &method,
                                 const QString &token, const QString &device,
                                 const QJsonObject &body, Callback callback) {
    Utils::Out::outMsg("[router] request " + feature.toStdString() + " " + path.toStdString());
    const QString id = proto_ ? proto_->request(path, method, token, device,
        body.isEmpty() ? QString() : QJsonDocument(body).toJson(QJsonDocument::Compact)) : QString();
    if (id.isEmpty()) {
        Pending p{feature, path, method, token, device, body, callback};
        pending_.insert(QStringLiteral("http:") + path + QString::number(quintptr(this)), p);
        fallback(QStringLiteral("http:") + path + QString::number(quintptr(this)));
        return QString();
    }
    pending_.insert(id, Pending{feature, path, method, token, device, body, callback});
    QTimer::singleShot(8000, this, [this, id] { if (pending_.contains(id)) fallback(id); });
    return id;
}
void TransportRouter::finish(const QString &id, int status, const QString &error, const QString &json, const QString &transport) {
    auto it = pending_.find(id);
    if (it == pending_.end()) return;
    auto cb = it->callback;
    pending_.erase(it);
    Utils::Out::outMsg("[router] finish " + id.toStdString() + " status=" + std::to_string(status) + " via=" + transport.toStdString());
    if (cb) cb(status, error, json, transport);
}
void TransportRouter::fallback(const QString &id) {
    auto it = pending_.find(id);
    if (it == pending_.end()) return;
    Pending p = it.value();
    pending_.erase(it);
    if (!http_ || base_.isEmpty()) { if (p.callback) p.callback(0, QStringLiteral("http_unavailable"), QString(), QStringLiteral("HTTP")); return; }
    QNetworkRequest req(QUrl(base_ + p.path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    if (!p.token.isEmpty()) req.setRawHeader("Authorization", ("Bearer " + p.token).toUtf8());
    if (!p.device.isEmpty()) req.setRawHeader("x-device-id", p.device.toUtf8());
    QNetworkReply *reply = http_->sendCustomRequest(req, p.method.toUtf8(),
        QJsonDocument(p.body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, cb = p.callback]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray raw = reply->readAll();
        if (cb) cb(status, reply->errorString(), QString::fromUtf8(raw), QStringLiteral("HTTP"));
    });
}
