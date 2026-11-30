#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QTimer>

class QNetworkAccessManager;
class QNetworkReply;
class QWindow;

/// v35.11.0.1 客户端骨架控制器。
/// 只做窗口控制、设备 profile、能力描述和 gateway 健康探测；
/// 不持有业务数据，不伪造聊天/财务状态。
class AppController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString deviceId READ deviceId CONSTANT)
    Q_PROPERTY(QString deviceName READ deviceName CONSTANT)
    Q_PROPERTY(QString platform READ platform CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString backendBase READ backendBase WRITE setBackendBase NOTIFY backendBaseChanged)
    Q_PROPERTY(QString backendState READ backendState NOTIFY backendStateChanged)
    Q_PROPERTY(bool backendOnline READ backendOnline NOTIFY backendStateChanged)
    Q_PROPERTY(int latencyMs READ latencyMs NOTIFY backendStateChanged)
    Q_PROPERTY(QString capabilitiesJson READ capabilitiesJson NOTIFY capabilitiesChanged)

public:
    explicit AppController(QObject *parent = nullptr);

    QString appVersion() const;
    QString deviceId() const;
    QString deviceName() const;
    QString platform() const;
    QString qtVersion() const;
    QString backendBase() const;
    QString backendState() const;
    bool backendOnline() const;
    int latencyMs() const;
    QString capabilitiesJson() const;

    void setBackendBase(const QString &value);
    void setWindow(QWindow *window);

public slots:
    Q_INVOKABLE void refreshBackend();
    Q_INVOKABLE void reportCapabilities();
    Q_INVOKABLE void minimizeWindow();
    Q_INVOKABLE void toggleMaximize();
    Q_INVOKABLE void closeWindow();
    Q_INVOKABLE void startSystemMove();
    Q_INVOKABLE void startSystemResize(const QString &edge);

signals:
    void backendBaseChanged();
    void backendStateChanged();
    void capabilitiesChanged();

private:
    void finishHealth(QElapsedTimer timer, int httpStatus, const QString &error);
    QJsonObject profile() const;
    QString normalizedBase(const QString &value) const;

    QSettings settings_;
    QNetworkAccessManager *network_ = nullptr;
    QTimer healthTimer_;
    QWindow *window_ = nullptr;
    QString deviceId_;
    QString deviceName_;
    QString platform_;
    QString backendBase_;
    QString backendState_ = QStringLiteral("连接中");
    bool backendOnline_ = false;
    int latencyMs_ = 0;
};
