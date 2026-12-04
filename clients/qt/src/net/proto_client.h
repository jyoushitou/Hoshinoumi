#pragma once
#include <QObject>
#include <QTimer>
#include <QString>
#include <memory>
#include <thread>
#include <boost/asio/io_context.hpp>
#include <boost/asio/executor_work_guard.hpp>
#include <atomic>
#include <optional>

class ProtoClient final : public QObject {
    Q_OBJECT
public:
    explicit ProtoClient(QObject *parent = nullptr);
    ~ProtoClient() override;
    void connectTo(const QString &host, quint16 port);
    QString request(const QString &path, const QString &method, const QString &token,
                    const QString &device, const QString &paramsJson = QString());
    QString login(const QString &user, const QString &password, const QString &device);
signals:
    void connected();
    void disconnected(const QString &error);
    void response(const QString &requestId, int status, const QString &error, const QString &dataJson);
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
    std::thread ioThread_;
    boost::asio::io_context io_;
    std::optional<boost::asio::executor_work_guard<boost::asio::io_context::executor_type>> guard_;
    QTimer heartbeat_;
    bool awaitingPong_ = false;
    std::atomic<bool> ioRunning_{false};
};
