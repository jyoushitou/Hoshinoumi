#pragma once
#include <QObject>
#include <QHash>
#include <QVariant>
#include <QJsonObject>
#include <functional>
#include <memory>
class ProtoClient;
class QNetworkAccessManager;
class QNetworkReply;

class TransportRouter final : public QObject {
    Q_OBJECT
public:
    using Callback = std::function<void(int, const QString &, const QString &, const QString &)>;
    TransportRouter(ProtoClient *proto, QNetworkAccessManager *http, QObject *parent = nullptr);
    void setHttpBase(const QString &base);
    QString request(const QString &feature, const QString &path, const QString &method,
                    const QString &token, const QString &device,
                    const QJsonObject &body, Callback callback);
private:
    struct Pending { QString feature; QString path; QString method; QString token; QString device;
                     QJsonObject body; Callback callback; };
    void fallback(const QString &id);
    void finish(const QString &id, int status, const QString &error, const QString &json, const QString &transport);
    ProtoClient *proto_;
    QNetworkAccessManager *http_;
    QString base_;
    QHash<QString, Pending> pending_;
};
