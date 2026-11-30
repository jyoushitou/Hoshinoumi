#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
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
    Q_PROPERTY(QString userQq READ userQq NOTIFY authChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY authChanged)
    Q_PROPERTY(bool authBusy READ authBusy NOTIFY authChanged)
    Q_PROPERTY(QString authError READ authError NOTIFY authChanged)
    Q_PROPERTY(QString settingsPath READ settingsPath CONSTANT)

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
    QString userQq() const;
    bool loggedIn() const;
    bool authBusy() const;
    QString authError() const;
    QString settingsPath() const;

    void setBackendBase(const QString &value);
    void setWindow(QWindow *window);

public slots:
    Q_INVOKABLE void refreshBackend();
    Q_INVOKABLE void login(const QString &user, const QString &password);
    Q_INVOKABLE void logout();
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
    void authChanged();

private:
    void finishHealth(QElapsedTimer timer, int httpStatus, const QString &error);
    void restoreSession();
    void finishLogin(QNetworkReply *reply);
    void finishRestore(QNetworkReply *reply);
    void setAuthState(bool loggedIn, const QString &error = QString());
    QString authHeader() const;
    QJsonObject profile() const;
    static QString resolveSettingsFile();
    void loadSettings();
    void saveSettings();
    QString normalizedBase(const QString &value) const;

    QJsonObject settings_;
    QString settingsFile_;
    QNetworkAccessManager *network_ = nullptr;
    QTimer healthTimer_;
    QWindow *window_ = nullptr;
    QString deviceId_;
    QString deviceName_;
    QString platform_;
    QString backendBase_;
    QString accessToken_;
    QString userQq_;
    QString pendingUser_;
    QString authError_;
    bool loggedIn_ = false;
    bool authBusy_ = false;
    bool restored_ = false;
    QString backendState_ = QStringLiteral("连接中");
    bool backendOnline_ = false;
    int latencyMs_ = 0;
};
