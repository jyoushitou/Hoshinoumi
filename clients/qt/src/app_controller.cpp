#include "app_controller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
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
    , settings_(QSettings::IniFormat, QSettings::UserScope,
                QStringLiteral("Hoshinoumi"), QStringLiteral("HoshinoumiQt"))
    , network_(new QNetworkAccessManager(this))
    , deviceName_(QHostInfo::localHostName())
    , platform_(QSysInfo::prettyProductName())
{
    deviceId_ = settings_.value(QStringLiteral("client/device_id")).toString().trimmed();
    if (deviceId_.isEmpty())
    {
        deviceId_ = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings_.setValue(QStringLiteral("client/device_id"), deviceId_);
    }
    backendBase_ = normalizedBase(settings_.value(QStringLiteral("client/backend_base"), QString::fromLatin1(kDefaultBackend)).toString());

    healthTimer_.setInterval(15000);
    connect(&healthTimer_, &QTimer::timeout, this, &AppController::refreshBackend);
    healthTimer_.start();

    QTimer::singleShot(120, this, &AppController::refreshBackend);
    QTimer::singleShot(220, this, &AppController::reportCapabilities);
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

void AppController::setBackendBase(const QString &value)
{
    const QString next = normalizedBase(value);
    if (next.isEmpty() || next == backendBase_)
        return;
    backendBase_ = next;
    settings_.setValue(QStringLiteral("client/backend_base"), backendBase_);
    emit backendBaseChanged();
    refreshBackend();
}

void AppController::setWindow(QWindow *window)
{
    window_ = window;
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
