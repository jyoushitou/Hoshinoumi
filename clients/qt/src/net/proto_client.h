#pragma once
#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QByteArray>
#include <QVector>
#include <QPair>

class ProtoClient final : public QObject {
    Q_OBJECT
public:
    explicit ProtoClient(QObject *parent = nullptr);
    ~ProtoClient() override;
    void connectTo(const QString &host, quint16 port);
    QString request(const QString &path, const QString &method, const QString &token,
                    const QString &device, const QString &paramsJson = QString());
    QString login(const QString &user, const QString &password, const QString &device);
    bool ready() const { return ready_; }
signals:
    void connected();
    void disconnected(const QString &error);
    void response(const QString &requestId, int status, const QString &error, const QString &dataJson);
private:
    void sendFrame(quint64 msgId, const QByteArray &body);
    void processBuffer();
    void sendPing();
    void fail(const QString &error);
    QTcpSocket socket_;
    QTimer heartbeat_;
    QTimer connectTimeout_;
    QByteArray buffer_;
    QVector<QPair<QString, QByteArray>> queued_;
    bool ready_ = false;
    bool awaitingPong_ = false;
    bool failing_ = false;
};
