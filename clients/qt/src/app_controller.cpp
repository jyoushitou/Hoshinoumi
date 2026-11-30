#include "app_controller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QHostInfo>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUuid>
#include <QWindow>
#include <QDebug>

namespace {
constexpr auto kDefaultBackend = "http://127.0.0.1:27005";
constexpr auto kAppVersion = "35.11.0.1";
}

AppController::AppController(QObject *parent)
    : QObject(parent)
    , settingsFile_(resolveSettingsFile())
    , network_(new QNetworkAccessManager(this))
    , deviceName_(QHostInfo::localHostName())
    , platform_(QSysInfo::prettyProductName())
{
    loadSettings();
    deviceId_ = settings_.value(QStringLiteral("client/device_id")).toString().trimmed();
    if (deviceId_.isEmpty())
    {
        deviceId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings_.insert(QStringLiteral("client/device_id"), deviceId_);
        saveSettings();
    }
    backendBase_ = normalizedBase(settings_.value(QStringLiteral("client/backend_base")).toString(QString::fromLatin1(kDefaultBackend)));

    healthTimer_.setInterval(15000);
    connect(&healthTimer_, &QTimer::timeout, this, &AppController::refreshBackend);
    healthTimer_.start();

    accessToken_ = settings_.value(QStringLiteral("auth/access")).toString();
    userQq_ = settings_.value(QStringLiteral("auth/user_qq")).toString();

    QTimer::singleShot(120, this, &AppController::refreshBackend);
    QTimer::singleShot(180, this, &AppController::restoreSession);
    QTimer::singleShot(260, this, &AppController::reportCapabilities);
}

QString AppController::appVersion() const { return QString::fromLatin1(kAppVersion); }
QString AppController::deviceId() const { return deviceId_; }
QString AppController::deviceName() const { return deviceName_; }
QString AppController::platform() const { return platform_; }
QString AppController::qtVersion() const { return QString::fromLatin1(qVersion()); }
QString AppController::backendBase() const { return backendBase_; }
QString AppController::backendState() const { return backendState_; }
bool AppController::backendOnline() const { return backendOnline_; }
int AppController::latencyMs() const { return latencyMs_; }
QString AppController::capabilitiesJson() const
{
    return QString::fromUtf8(QJsonDocument(profile()).toJson(QJsonDocument::Compact));
}

QString AppController::userQq() const { return userQq_; }
bool AppController::loggedIn() const { return loggedIn_; }
bool AppController::authBusy() const { return authBusy_; }
QString AppController::authError() const { return authError_; }
QString AppController::settingsPath() const { return settingsFile_; }

void AppController::setBackendBase(const QString &value)
{
    const QString next = normalizedBase(value);
    if (next.isEmpty() || next == backendBase_)
        return;
    backendBase_ = next;
    settings_.insert(QStringLiteral("client/backend_base"), backendBase_);
    saveSettings();
    emit backendBaseChanged();
    refreshBackend();
}

void AppController::setWindow(QWindow *window)
{
    window_ = window;
}

void AppController::login(const QString &user, const QString &password)
{
    if (authBusy_)
        return;
    const QString qq = user.trimmed();
    if (qq.isEmpty())
    {
        setAuthState(false, QStringLiteral("请填写 QQ"));
        return;
    }
    if (password.size() < 8)
    {
        setAuthState(false, QStringLiteral("密码至少 8 位"));
        return;
    }

    pendingUser_ = qq;
    authError_.clear();
    authBusy_ = true;
    emit authChanged();

    QJsonObject body;
    body[QStringLiteral("user_id")] = qq;
    body[QStringLiteral("password")] = password;
    body[QStringLiteral("device_id")] = deviceId_;

    QNetworkRequest request(QUrl(backendBase_ + QStringLiteral("/api/login")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("HoshinoumiQt/%1").arg(QString::fromLatin1(kAppVersion)));
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishLogin(reply); });
}

void AppController::finishLogin(QNetworkReply *reply)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray raw = reply->readAll();
    QJsonObject root = QJsonDocument::fromJson(raw).object();
    const QString error = root.value(QStringLiteral("error")).toString();

    if (status >= 200 && status < 300 && root.value(QStringLiteral("ok")).toBool())
    {
        const QJsonObject data = root.value(QStringLiteral("data")).toObject();
        accessToken_ = data.value(QStringLiteral("access")).toString();
        userQq_ = data.value(QStringLiteral("user_id")).toString(pendingUser_);
        if (!accessToken_.isEmpty())
        {
            settings_.insert(QStringLiteral("auth/access"), accessToken_);
            settings_.insert(QStringLiteral("auth/user_qq"), userQq_);
            saveSettings();
            authBusy_ = false;
            setAuthState(true);
            return;
        }
    }

    authBusy_ = false;
    if (error == QStringLiteral("device_in_use"))
        setAuthState(false, QStringLiteral("该设备已登录其他账号，请先退出当前账号"));
    else if (error == QStringLiteral("password_setup_required"))
        setAuthState(false, QStringLiteral("该 QQ 还没有密码，请先使用 setup code 设置"));
    else if (error == QStringLiteral("device_required"))
        setAuthState(false, QStringLiteral("设备 ID 无效，请重启客户端"));
    else if (status == 401 || error == QStringLiteral("invalid_credentials"))
        setAuthState(false, QStringLiteral("QQ 或密码不正确"));
    else if (error == QStringLiteral("too_many_attempts"))
        setAuthState(false, QStringLiteral("尝试次数过多，请稍后再试"));
    else
        setAuthState(false, QStringLiteral("登录失败：%1").arg(error.isEmpty() ? QStringLiteral("请检查后端") : error));
}

void AppController::restoreSession()
{
    if (accessToken_.isEmpty())
    {
        setAuthState(false);
        return;
    }
    authBusy_ = true;
    emit authChanged();
    QNetworkRequest request(QUrl(backendBase_ + QStringLiteral("/api/status")));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishRestore(reply); });
}

void AppController::finishRestore(QNetworkReply *reply)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    authBusy_ = false;
    if (status >= 200 && status < 300)
    {
        setAuthState(true);
        return;
    }
    accessToken_.clear();
    settings_.remove(QStringLiteral("auth/access"));
    saveSettings();
    setAuthState(false);
}

void AppController::logout()
{
    if (!accessToken_.isEmpty())
    {
        QNetworkRequest request(QUrl(backendBase_ + QStringLiteral("/api/logout")));
        request.setRawHeader("Authorization", authHeader().toUtf8());
        request.setRawHeader("x-device-id", deviceId_.toUtf8());
        QNetworkReply *reply = network_->post(request, QByteArray("{}"));
        connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
    }
    accessToken_.clear();
    settings_.remove(QStringLiteral("auth/access"));
    settings_.remove(QStringLiteral("auth/user_qq"));
    saveSettings();
    userQq_.clear();
    setAuthState(false, QStringLiteral("已退出登录"));
}

void AppController::setAuthState(bool loggedIn, const QString &error)
{
    const bool changed = loggedIn_ != loggedIn || authError_ != error;
    loggedIn_ = loggedIn;
    authError_ = error;
    if (changed)
        emit authChanged();
}

void AppController::refreshBackend()
{
    if (!network_)
        return;

    QNetworkRequest request(QUrl(backendBase_ + QStringLiteral("/healthz")));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("HoshinoumiQt/%1").arg(QString::fromLatin1(kAppVersion)));
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);

    QElapsedTimer timer;
    timer.start();
    QNetworkReply *reply = network_->get(request);
    auto *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
    timeout->start(3500);
    connect(reply, &QNetworkReply::finished, this, [this, reply, timer]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString error = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        finishHealth(timer, status, error);
    });
}

void AppController::finishHealth(QElapsedTimer timer, int httpStatus, const QString &error)
{
    const bool ok = error.isEmpty() && httpStatus >= 200 && httpStatus < 300;
    const bool changed = backendOnline_ != ok || backendState_ != (ok ? QStringLiteral("已连接") : QStringLiteral("未连接"));

    latencyMs_ = ok ? int(timer.elapsed()) : 0;
    backendOnline_ = ok;
    backendState_ = ok ? QStringLiteral("已连接") : QStringLiteral("未连接");

    if (!ok && !error.isEmpty())
        backendState_ = QStringLiteral("未连接");
    if (changed)
        emit backendStateChanged();
    else if (ok)
        emit backendStateChanged();
}

void AppController::reportCapabilities()
{
    const QJsonObject data = profile();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const QString path = dir + QStringLiteral("/client_profile.json");
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        file.write(QJsonDocument(data).toJson(QJsonDocument::Indented));
        file.close();
    }
    qInfo().noquote() << "[Qt] device profile:" << QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
    emit capabilitiesChanged();
}

void AppController::minimizeWindow()
{
    if (window_)
        window_->showMinimized();
}

void AppController::toggleMaximize()
{
    if (!window_)
        return;
    if (window_->visibility() == QWindow::Maximized)
        window_->showNormal();
    else
        window_->showMaximized();
}

void AppController::closeWindow()
{
    if (window_)
        window_->close();
    else
        QCoreApplication::quit();
}

void AppController::startSystemMove()
{
    if (window_)
        window_->startSystemMove();
}

void AppController::startSystemResize(const QString &edge)
{
    if (!window_)
        return;
    Qt::Edges edges;
    if (edge.contains(QStringLiteral("left")))
        edges |= Qt::LeftEdge;
    if (edge.contains(QStringLiteral("right")))
        edges |= Qt::RightEdge;
    if (edge.contains(QStringLiteral("top")))
        edges |= Qt::TopEdge;
    if (edge.contains(QStringLiteral("bottom")))
        edges |= Qt::BottomEdge;
    if (!edges)
        return;
    window_->startSystemResize(edges);
}

QString AppController::authHeader() const
{
    return accessToken_.isEmpty() ? QString() : QStringLiteral("Bearer ") + accessToken_;
}

QString AppController::resolveSettingsFile()
{
    const QString appConfig = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QString appDir = QCoreApplication::applicationDirPath() + QStringLiteral("/data");
    const QStringList candidates{appConfig, appDir};
    for (const QString &dirPath : candidates)
    {
        QDir dir(dirPath);
        if (!dir.mkpath(QStringLiteral(".")))
            continue;
        const QString probePath = dir.filePath(QStringLiteral(".write-test"));
        QFile probe(probePath);
        if (!probe.open(QIODevice::WriteOnly | QIODevice::Truncate))
            continue;
        probe.write("ok");
        probe.close();
        probe.remove();
        return dir.filePath(QStringLiteral("settings.ini"));
    }
    return QDir::tempPath() + QStringLiteral("/hoshinoumi-qt-settings.ini");
}

void AppController::loadSettings()
{
    QFile file(settingsFile_);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (doc.isObject())
        settings_ = doc.object();
}

void AppController::saveSettings()
{
    QDir().mkpath(QFileInfo(settingsFile_).absolutePath());
    QSaveFile file(settingsFile_);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(settings_).toJson(QJsonDocument::Indented));
    file.commit();
}

QJsonObject AppController::profile() const
{
    QJsonObject supports;
    supports[QStringLiteral("frameless")] = true;
    supports[QStringLiteral("sse")] = false;
    supports[QStringLiteral("tray")] = false;
    supports[QStringLiteral("notifications")] = false;
    supports[QStringLiteral("system_move")] = true;

    QJsonObject data;
    data[QStringLiteral("kind")] = QStringLiteral("qt-desktop");
    data[QStringLiteral("app_version")] = appVersion();
    data[QStringLiteral("device_id")] = deviceId_;
    data[QStringLiteral("device_name")] = deviceName_;
    data[QStringLiteral("platform")] = platform_;
    data[QStringLiteral("qt_version")] = qtVersion();
    data[QStringLiteral("supports")] = supports;
    return data;
}

QString AppController::normalizedBase(const QString &value) const
{
    QString base = value.trimmed();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    return base;
}
