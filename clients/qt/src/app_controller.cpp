#include "app_controller.h"
#include "secret_store.h"
#include "Utils.h"

#include <QAudioFormat>
#include <QAudioSource>
#include <QBuffer>
#include <QCursor>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QWidget>
#include <QQuickWindow>
#include <QRegion>
#include <QPainter>
#include <QApplication>
#include <QCoreApplication>
#include <QMediaDevices>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QScreen>
#include <QMimeData>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QCryptographicHash>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
#include <QHostInfo>
#include <QNetworkInterface>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QUrlQuery>
#include <QStandardPaths>
#include <QSysInfo>
#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>
#include <QUuid>
#include <QWindow>
#include <QDebug>

#ifdef Q_OS_WIN
#include <dwmapi.h>
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#endif

namespace {
constexpr auto kDefaultBackend = "http://127.0.0.1:27005";
constexpr auto kAppVersion = "35.13.4.1";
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
    protoPort_ = settings_.value(QStringLiteral("client/proto_port")).toInt(27008);
    if (protoPort_ <= 0 || protoPort_ > 65535) protoPort_ = 27008;
    resolveBackendHost();

    endpointId_ = settings_.value(QStringLiteral("realtime/endpoint_id")).toInt();
    endpointToken_ = settings_.value(QStringLiteral("realtime/endpoint_token")).toString();
    afterId_ = settings_.value(QStringLiteral("realtime/after_id")).toInt();

    connect(&protoClient_, &ProtoClient::connected, this, [this]() {
        protoReconnectAttempt_ = 0;
        protoReconnectTimer_.stop();
        Utils::Out::outMsg("[proto] reconnected");
        Utils::Out::outMsg("[proto] reconnected");
        if (protoLoginPending_ && !protoLoginUser_.isEmpty())
        {
            protoLoginPending_ = false;
            protoLoginRequestId_ = protoClient_.login(protoLoginUser_, protoLoginPassword_, deviceId_);
            return;
        }
        if (loggedIn_ && !accessToken_.isEmpty())
        {
            transportMode_ = QStringLiteral("Proto");
            emit transportModeChanged();
            refreshConversations();
        }
    });
    connect(&protoClient_, &ProtoClient::response, this, &AppController::finishProtoLogin);
    connect(&protoClient_, &ProtoClient::disconnected, this, [this](const QString &error) {
        Utils::Out::outMsg("[proto] disconnected: " + error.toStdString());
        Utils::Out::flush();
        if (accessToken_.isEmpty())
            return;
        transportMode_ = QStringLiteral("HTTP");
        emit transportModeChanged();
        scheduleProtoReconnect();
    });
    transport_ = std::make_unique<TransportRouter>(&protoClient_, network_, this);
    connect(transport_.get(), &TransportRouter::featureStatusChanged, this,
        [this](const QString &feature, const QString &transport, int status, int latency) {
            QVariantMap info;
            info[QStringLiteral("transport")] = transport;
            info[QStringLiteral("status")] = status;
            info[QStringLiteral("latency")] = latency;
            info[QStringLiteral("ok")] = status >= 200 && status < 300;
            featureTransport_[feature] = info;
            emit featureTransportChanged();
        });
    transport_->setHttpBase(httpBase());
    protoReconnectTimer_.setSingleShot(true);
    connect(&protoReconnectTimer_, &QTimer::timeout, this, &AppController::connectProtoTransport);

    healthTimer_.setInterval(15000);
    connect(&healthTimer_, &QTimer::timeout, this, &AppController::refreshBackend);
    healthTimer_.start();

    streamRetry_.setSingleShot(true);
    connect(&streamRetry_, &QTimer::timeout, this, &AppController::startRealtime);
    streamPollTimer_.setInterval(1200);
    connect(&streamPollTimer_, &QTimer::timeout, this, &AppController::recoverStream);

    recordTimer_.setSingleShot(true);
    connect(&recordTimer_, &QTimer::timeout, this, &AppController::toggleRecording);

    mediaNoticeTimer_.setSingleShot(true);
    connect(&mediaNoticeTimer_, &QTimer::timeout, this, [this]() {
        mediaNotice_.clear();
        emit mediaNoticeChanged();
    });

    auto loadSecret = [this](const QString &key) -> QString {
        const QString stored = settings_.value(key).toString();
        if (stored.isEmpty())
            return QString();
        if (!stored.startsWith(QStringLiteral("dpapi:")) && SecretStore::available())
        {
            const QString protectedValue = SecretStore::protect(stored);
            if (!protectedValue.isEmpty())
            {
                settings_.insert(key, protectedValue);
                saveSettings();
            }
            return stored;
        }
        return SecretStore::unprotect(stored);
    };
    accessToken_ = loadSecret(QStringLiteral("auth/access"));
    refreshToken_ = loadSecret(QStringLiteral("auth/refresh"));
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
void AppController::connectProtoTransport()
{
    const QString host = QUrl(backendBase_).host();
    if (host.isEmpty())
        return;
    Utils::Out::outMsg("[proto] connect attempt");
    protoClient_.connectTo(host, static_cast<quint16>(protoPort_));
}

void AppController::scheduleProtoReconnect()
{
    protoReconnectTimer_.stop();
    const int delay = qMin(30000, 1000 * (1 << qMin(protoReconnectAttempt_, 4)));
    Utils::Out::outMsg("[proto] reconnect in " + std::to_string(delay) + "ms");
    Utils::Out::flush();
    ++protoReconnectAttempt_;
    protoReconnectTimer_.start(delay);
}

QString AppController::httpBase() const
{
    QUrl url(backendBase_);
    if (url.port() == protoPort_)
        url.setPort(27005);
    QString base = url.toString();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    return base;
}

QVariantList AppController::memoryItems() const { return memoryItems_; }
QVariantMap AppController::memoryProfile() const { return memoryProfile_; }
QVariantMap AppController::memoryStats() const { return memoryStats_; }
bool AppController::memoryLoading() const { return memoryLoading_; }
QString AppController::memoryError() const { return memoryError_; }
void AppController::loadMemories()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    memoryLoading_ = true;
    memoryError_.clear();
    emit memoryChanged();
    transport_->request(QStringLiteral("memory"), QStringLiteral("/api/memory"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(transport);
            memoryLoading_ = false;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            if (status < 200 || status >= 300)
            {
                memoryError_ = QStringLiteral("记忆加载失败（%1）").arg(status);
                emit memoryChanged();
                return;
            }
            const QJsonObject nested = root.value(QStringLiteral("data")).toObject();
            const QJsonObject data = nested.isEmpty() ? root : nested;
            memoryItems_ = data.value(QStringLiteral("items")).toArray().toVariantList();
            memoryProfile_ = data.value(QStringLiteral("profile")).toObject().toVariantMap();
            memoryStats_ = data.value(QStringLiteral("stats")).toObject().toVariantMap();
            emit memoryChanged();
        });
}
void AppController::setMemoryLongterm(int id, bool longterm)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    QJsonObject body; body[QStringLiteral("longterm")] = longterm;
    const QString path = QStringLiteral("/api/memory/items/%1").arg(id);
    transport_->request(QStringLiteral("memory"), path, QStringLiteral("PATCH"), accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &, const QString &) { if (status >= 200 && status < 300) loadMemories(); });
}
void AppController::deleteMemory(int id)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    const QString path = QStringLiteral("/api/memory/items/%1").arg(id);
    transport_->request(QStringLiteral("memory"), path, QStringLiteral("DELETE"), accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &, const QString &) { if (status >= 200 && status < 300) loadMemories(); });
}
QVariantMap AppController::relationData() const { return relationData_; }
QVariantList AppController::relationEvents() const { return relationEvents_; }
bool AppController::relationLoading() const { return relationLoading_; }
QString AppController::relationError() const { return relationError_; }
void AppController::loadRelation()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    relationLoading_ = true;
    relationError_.clear();
    emit relationChanged();
    transport_->request(QStringLiteral("relation"), QStringLiteral("/api/relation"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(transport);
            relationLoading_ = false;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            if (status < 200 || status >= 300 || !root.value(QStringLiteral("ok")).toBool())
            {
                relationError_ = QStringLiteral("关系加载失败（%1）").arg(status);
                emit relationChanged();
                return;
            }
            relationData_ = root.toVariantMap();
            relationEvents_ = root.value(QStringLiteral("events")).toArray().toVariantList();
            emit relationChanged();
        });
}
QVariantMap AppController::savingsOverview() const { return savingsOverview_; }
QVariantList AppController::savingsGoals() const { return savingsGoals_; }
QVariantList AppController::savingsMonthly() const { return savingsMonthly_; }
bool AppController::savingsLoading() const { return savingsLoading_; }
QString AppController::savingsError() const { return savingsError_; }
QVariantList AppController::savingsAccounts() const { return savingsAccounts_; }
QVariantList AppController::savingsFixed() const { return savingsFixed_; }
QVariantList AppController::savingsFunds() const { return savingsFunds_; }
QVariantList AppController::savingsFrozen() const { return savingsFrozen_; }
void AppController::addSavingsEntry(const QString &kind, const QString &account, const QString &amount, const QString &category, const QString &note)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    QJsonObject body;
    body[QStringLiteral("kind")] = kind;
    body[QStringLiteral("account")] = account.trimmed();
    body[QStringLiteral("amount")] = amount.trimmed();
    body[QStringLiteral("category")] = category.trimmed();
    body[QStringLiteral("note")] = note.trimmed();
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/entries"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300) loadSavings();
            else
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsError_ = root.value(QStringLiteral("message")).toString(QStringLiteral("记账失败"));
                emit savingsChanged();
            }
        });
}

void AppController::loadSavings()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    savingsLoading_ = true;
    savingsError_.clear();
    emit savingsChanged();
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/overview"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
                savingsOverview_ = QJsonDocument::fromJson(json.toUtf8()).object().toVariantMap();
            else
                savingsError_ = QStringLiteral("存钱总览加载失败（%1）").arg(status);
            savingsLoading_ = false;
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/goals"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsGoals_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/monthly"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status < 200 || status >= 300) return;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            savingsMonthly_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsAccounts_ = root.value(QStringLiteral("accounts")).toArray().toVariantList();
            }
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/fixed"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsFixed_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/funds"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsFunds_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            emit savingsChanged();
        });
    transport_->request(QStringLiteral("savings"), QStringLiteral("/api/savings/frozen"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                savingsFrozen_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            emit savingsChanged();
        });
}
QVariantList AppController::weeklyWeeks() const { return weeklyWeeks_; }
QVariantList AppController::weeklyCourses() const { return weeklyCourses_; }
int AppController::weeklyWeek() const { return weeklyWeek_; }
bool AppController::weeklyLoading() const { return weeklyLoading_; }
QString AppController::weeklyError() const { return weeklyError_; }
void AppController::loadWeeklyPlan(int week)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    if (week > 0) weeklyWeek_ = week;
    weeklyLoading_ = true;
    weeklyError_.clear();
    emit weeklyChanged();
    transport_->request(QStringLiteral("weekly"), QStringLiteral("/api/weekly-plan/weeks"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                weeklyWeeks_ = root.value(QStringLiteral("weeks")).toArray().toVariantList();
            }
            emit weeklyChanged();
        });
    const QString path = QStringLiteral("/api/weekly-plan?week=%1").arg(weeklyWeek_);
    transport_->request(QStringLiteral("weekly"), path, QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            weeklyLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                weeklyCourses_ = root.value(QStringLiteral("courses")).toArray().toVariantList();
            }
            else
            {
                weeklyError_ = QStringLiteral("周计划加载失败（%1）").arg(status);
            }
            emit weeklyChanged();
        });
}
QVariantMap AppController::infoData() const { return infoData_; }
bool AppController::infoLoading() const { return infoLoading_; }
QString AppController::infoError() const { return infoError_; }
void AppController::loadInfo()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    infoLoading_ = true;
    infoError_.clear();
    emit infoChanged();
    transport_->request(QStringLiteral("info"), QStringLiteral("/api/status"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            infoLoading_ = false;
            if (status >= 200 && status < 300)
            {
                infoData_ = QJsonDocument::fromJson(json.toUtf8()).object().toVariantMap();
            }
            else
            {
                infoError_ = QStringLiteral("信息加载失败（%1）").arg(status);
            }
            emit infoChanged();
        });
}
QVariantList AppController::personas() const { return personas_; }
QVariantMap AppController::personaDetail() const { return personaDetail_; }
QString AppController::activePersona() const { return activePersona_; }
bool AppController::personaLoading() const { return personaLoading_; }
QString AppController::personaError() const { return personaError_; }
void AppController::loadPersonas()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    personaLoading_ = true;
    personaError_.clear();
    emit personaChanged();
    transport_->request(QStringLiteral("persona"), QStringLiteral("/api/persona"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            personaLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                personas_ = root.value(QStringLiteral("data")).toArray().toVariantList();
                activePersona_ = root.value(QStringLiteral("active")).toString();
                if (personaDetail_.isEmpty() && !personas_.isEmpty())
                {
                    const QString first = personas_.first().toMap().value(QStringLiteral("name")).toString();
                    if (!first.isEmpty()) selectPersona(first);
                }
            }
            else
            {
                personaError_ = QStringLiteral("人设加载失败（%1）").arg(status);
            }
            emit personaChanged();
        });
}
void AppController::selectPersona(const QString &name)
{
    if (!transport_ || accessToken_.isEmpty() || name.isEmpty()) return;
    const QString path = QStringLiteral("/api/persona?name=%1&full=1").arg(QString::fromLatin1(QUrl::toPercentEncoding(name)));
    transport_->request(QStringLiteral("persona"), path, QStringLiteral("GET"), accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                personaDetail_ = root.value(QStringLiteral("data")).toObject().toVariantMap();
                emit personaChanged();
            }
        });
}
void AppController::activatePersona(const QString &name)
{
    if (!transport_ || accessToken_.isEmpty() || name.isEmpty()) return;
    QJsonObject body; body[QStringLiteral("name")] = name;
    transport_->request(QStringLiteral("persona"), QStringLiteral("/api/persona/activate"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &, const QString &) {
            if (status >= 200 && status < 300) loadPersonas();
            else { personaError_ = QStringLiteral("切换人设失败（%1）").arg(status); emit personaChanged(); }
        });
}

void AppController::importPersonaFile(const QUrl &url)
{
    QFile file(url.toLocalFile());
    if (!file.open(QIODevice::ReadOnly))
    {
        personaError_ = QStringLiteral("无法读取人设文件");
        emit personaChanged();
        return;
    }
    const QByteArray raw = file.readAll();
    QJsonObject body;
    // 自定义人设包是 zip（.hoshinoumi.persona）；JSON 卡直接按 data 导入
    if (raw.startsWith("PK") || file.fileName().endsWith(QStringLiteral(".persona"), Qt::CaseInsensitive))
    {
        body[QStringLiteral("package_base64")] = QString::fromLatin1(raw.toBase64());
    }
    else
    {
        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject())
        {
            personaError_ = QStringLiteral("人设 JSON 格式错误");
            emit personaChanged();
            return;
        }
        body[QStringLiteral("data")] = doc.object();
    }
    transport_->request(QStringLiteral("persona"), QStringLiteral("/api/persona/import"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300) loadPersonas();
            else
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                personaError_ = root.value(QStringLiteral("message")).toString(QStringLiteral("导入失败"));
                emit personaChanged();
            }
        });
}

void AppController::createPersona(const QString &name, const QString &display, const QString &prompt, const QString &supplement, const QString &life)
{
    QJsonObject data;
    data[QStringLiteral("name")] = name.trimmed();
    data[QStringLiteral("display")] = display.trimmed();
    data[QStringLiteral("prompt")] = prompt.trimmed();
    data[QStringLiteral("supplement")] = supplement.trimmed();
    data[QStringLiteral("life")] = life.trimmed();
    QJsonObject body;
    body[QStringLiteral("data")] = data;
    transport_->request(QStringLiteral("persona"), QStringLiteral("/api/persona/import"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300) { loadPersonas(); }
            else
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                personaError_ = root.value(QStringLiteral("message")).toString(QStringLiteral("新建失败"));
                emit personaChanged();
            }
        });
}

void AppController::exportPersonaFile(const QString &name, const QUrl &url)
{
    const QString path = QStringLiteral("/api/persona/export?name=%1&format=json")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(name)));
    transport_->request(QStringLiteral("persona"), path, QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [url](int status, const QString &, const QString &json, const QString &) {
            if (status < 200 || status >= 300) return;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            QFile out(url.toLocalFile());
            if (out.open(QIODevice::WriteOnly | QIODevice::Truncate))
                out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        });
}
QPoint AppController::cursorPos() const { return QCursor::pos(); }

namespace {
class DragPreviewWidget : public QWidget
{
public:
    explicit DragPreviewWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowTransparentForInput
                       | Qt::WindowDoesNotAcceptFocus | Qt::WindowStaysOnTopHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        resize(310, 92);
    }
    void setLabel(const QString &label) { label_ = label; update(); }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF card(1, 1, width() - 2, height() - 2);
        p.setPen(QPen(QColor("#93b7fa"), 1.2));
        p.setBrush(QColor("#f8fbff"));
        p.drawRoundedRect(card, 10, 10);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#dbeafe"));
        p.drawRoundedRect(QRectF(12, 12, 32, 32), 9, 9);
        p.setPen(QColor("#1d4ed8"));
        QFont f = p.font(); f.setPixelSize(12); f.setBold(true); p.setFont(f);
        p.drawText(QRectF(12, 12, 32, 32), Qt::AlignCenter, QStringLiteral("友"));
        p.setPen(QColor("#1e3a5f"));
        f.setPixelSize(10); f.setBold(true); p.setFont(f);
        p.drawText(QRectF(54, 16, 244, 20), Qt::AlignLeft | Qt::AlignVCenter, label_);
        p.setPen(QColor("#8a9bb0"));
        f.setPixelSize(8); f.setBold(false); p.setFont(f);
        p.drawText(QRectF(54, 40, 244, 16), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("拖动中，松手后创建悬浮窗"));
    }
private:
    QString label_;
};
}

void AppController::showDragPreview(const QString &kind, int x, int y)
{
    if (!dragPreview_)
        dragPreview_ = new DragPreviewWidget();
    static_cast<DragPreviewWidget *>(dragPreview_)->setLabel(
        kind == QStringLiteral("chat") ? QStringLiteral("聊天 · 松手成为独立窗口")
                                       : QStringLiteral("状态卡 · 松手成为独立窗口"));
    dragPreviewKind_ = kind;
    if (!dragPreviewTimer_)
    {
        dragPreviewTimer_ = new QTimer(this);
        dragPreviewTimer_->setInterval(16);
        QObject::connect(dragPreviewTimer_, &QTimer::timeout, this, [this]() {
            if (!dragPreview_ || !dragPreview_->isVisible()) return;
            const QPoint pos = QCursor::pos();
            dragPreview_->move(pos + QPoint(12, 12));
#ifdef Q_OS_WIN
            if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
            {
                dragPreviewTimer_->stop();
                dragPreview_->hide();
                emit dragPreviewFinished(dragPreviewKind_, pos.x(), pos.y());
            }
#endif
        });
    }
    dragPreview_->move(QCursor::pos() + QPoint(12, 12));
    dragPreview_->show();
    dragPreview_->raise();
    dragPreviewTimer_->start();
}

void AppController::moveDragPreview(int x, int y)
{
    Q_UNUSED(x); Q_UNUSED(y);
    if (dragPreview_ && dragPreview_->isVisible())
        dragPreview_->move(QCursor::pos() + QPoint(12, 12));
}

void AppController::hideDragPreview()
{
    if (dragPreviewTimer_) dragPreviewTimer_->stop();
    if (dragPreview_) dragPreview_->hide();
}

void AppController::roundFloatingWindow(QObject *window, int radius)
{
    auto *qw = qobject_cast<QQuickWindow *>(window);
    if (!qw || radius <= 0)
        return;
    const int w = qw->width();
    const int h = qw->height();
    QRegion mask(0, 0, w, h);
    const int r = qMin(radius, qMin(w, h) / 2);
    const QRect corners[4] = {
        QRect(0, 0, r, r), QRect(w - r, 0, r, r),
        QRect(0, h - r, r, r), QRect(w - r, h - r, r, r)
    };
    for (const QRect &c : corners)
    {
        QRegion square(c);
        QRegion circle(c, QRegion::Ellipse);
        mask -= square;
        mask += (circle & square);
    }
    qw->setMask(mask);
}

QVariantList AppController::commandCatalog() const { return commandCatalog_; }
QString AppController::commandResult() const { return commandResult_; }
bool AppController::commandLoading() const { return commandLoading_; }
QString AppController::commandError() const { return commandError_; }
void AppController::loadCommands()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    commandLoading_ = true;
    commandError_.clear();
    emit commandChanged();
    transport_->request(QStringLiteral("commands"), QStringLiteral("/api/commands"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            commandLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                commandCatalog_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            else
            {
                commandError_ = QStringLiteral("命令目录加载失败（%1）").arg(status);
            }
            emit commandChanged();
        });
}
void AppController::runCommand(const QString &command, const QString &argsText)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    QString raw = command.trimmed();
    while (raw.startsWith(QLatin1Char('!'))) raw.remove(0, 1);
    if (raw.isEmpty()) return;
    QJsonArray args;
    for (const QString &part : argsText.split(QLatin1Char(' '), Qt::SkipEmptyParts))
        args.append(part);
    QJsonObject body;
    body[QStringLiteral("command")] = raw;
    body[QStringLiteral("args")] = args;
    commandLoading_ = true;
    commandError_.clear();
    commandResult_.clear();
    emit commandChanged();
    transport_->request(QStringLiteral("commands"), QStringLiteral("/api/command"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            commandLoading_ = false;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            if (status >= 200 && status < 300 && root.value(QStringLiteral("success")).toBool())
                commandResult_ = root.value(QStringLiteral("result")).toString();
            else
                commandError_ = root.value(QStringLiteral("message")).toString(root.value(QStringLiteral("error")).toString(QStringLiteral("命令执行失败")));
            emit commandChanged();
        });
}
QVariantList AppController::files() const { return files_; }
bool AppController::filesLoading() const { return filesLoading_; }
QString AppController::filesError() const { return filesError_; }
qint64 AppController::filesUsed() const { return filesUsed_; }
qint64 AppController::filesQuota() const { return filesQuota_; }
void AppController::loadFiles()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    filesLoading_ = true;
    filesError_.clear();
    emit filesChanged();
    transport_->request(QStringLiteral("files"), QStringLiteral("/api/files"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            filesLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                files_ = root.value(QStringLiteral("data")).toArray().toVariantList();
                filesUsed_ = root.value(QStringLiteral("used")).toVariant().toLongLong();
                filesQuota_ = root.value(QStringLiteral("quota")).toVariant().toLongLong();
            }
            else filesError_ = QStringLiteral("文件列表加载失败（%1）").arg(status);
            emit filesChanged();
        });
}
void AppController::uploadFile(const QUrl &url)
{
    QFile file(url.toLocalFile());
    if (!file.open(QIODevice::ReadOnly))
    {
        filesError_ = QStringLiteral("无法读取文件");
        emit filesChanged();
        return;
    }
    const QByteArray data = file.readAll();
    if (data.isEmpty() || data.size() > 30 * 1024 * 1024)
    {
        filesError_ = QStringLiteral("文件为空或超过 30 MB");
        emit filesChanged();
        return;
    }
    QJsonObject init;
    init[QStringLiteral("name")] = QFileInfo(file).fileName();
    init[QStringLiteral("size")] = data.size();
    init[QStringLiteral("mime")] = QMimeDatabase().mimeTypeForFile(QFileInfo(file)).name();
    filesLoading_ = true;
    filesError_.clear();
    emit filesChanged();
    transport_->request(QStringLiteral("files"), QStringLiteral("/api/files/init"), QStringLiteral("POST"),
                        accessToken_, deviceId_, init,
        [this, data](int status, const QString &, const QString &json, const QString &) {
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            const QString id = root.value(QStringLiteral("id")).toString();
            if (status < 200 || status >= 300 || id.isEmpty())
            {
                filesLoading_ = false;
                filesError_ = root.value(QStringLiteral("message")).toString(QStringLiteral("上传初始化失败"));
                emit filesChanged();
                return;
            }
            const int chunkSize = qMax(65536, root.value(QStringLiteral("chunk_size")).toInt(4 * 1024 * 1024));
            auto send = std::make_shared<std::function<void(int)>>();
            *send = [this, data, id, chunkSize, send](int offset) {
                if (offset >= data.size())
                {
                    transport_->request(QStringLiteral("files"), QStringLiteral("/api/files/%1/complete").arg(id),
                                        QStringLiteral("POST"), accessToken_, deviceId_, QJsonObject(),
                        [this](int st, const QString &, const QString &, const QString &) {
                            filesLoading_ = false;
                            if (st >= 200 && st < 300) loadFiles();
                            else { filesError_ = QStringLiteral("上传完成失败"); emit filesChanged(); }
                        });
                    return;
                }
                const QByteArray chunk = data.mid(offset, chunkSize);
                QJsonObject body;
                body[QStringLiteral("offset")] = offset;
                body[QStringLiteral("data_base64")] = QString::fromLatin1(chunk.toBase64());
                transport_->request(QStringLiteral("files"), QStringLiteral("/api/files/%1/chunk").arg(id),
                                    QStringLiteral("PUT"), accessToken_, deviceId_, body,
                    [this, offset, chunk, send](int st, const QString &, const QString &, const QString &) {
                        if (st >= 200 && st < 300) { (*send)(offset + chunk.size()); }
                        else { filesLoading_ = false; filesError_ = QStringLiteral("分片上传失败"); emit filesChanged(); }
                    });
            };
            (*send)(0);
        });
}
void AppController::downloadFile(int id, const QUrl &url)
{
    const QString path = url.toLocalFile();
    QNetworkRequest req(QUrl(httpBase() + QStringLiteral("/api/files/%1/download").arg(id)));
    req.setRawHeader("Authorization", ("Bearer " + accessToken_).toUtf8());
    QNetworkReply *reply = network_->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) return;
        QFile out(path);
        if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) out.write(reply->readAll());
    });
}
void AppController::deleteFile(int id)
{
    transport_->request(QStringLiteral("files"), QStringLiteral("/api/files/%1").arg(id), QStringLiteral("DELETE"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &, const QString &) { if (status >= 200 && status < 300) loadFiles(); });
}
void AppController::shareFile(int id)
{
    QJsonObject body;
    body[QStringLiteral("expires_hours")] = 24;
    transport_->request(QStringLiteral("files"), QStringLiteral("/api/files/%1/share").arg(id), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status >= 200 && status < 300) { Q_UNUSED(json); loadFiles(); }
        });
}

QVariantList AppController::logs() const { return logs_; }
bool AppController::logsLoading() const { return logsLoading_; }
QString AppController::logsError() const { return logsError_; }
void AppController::loadLogs(int limit)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    logsLoading_ = true;
    logsError_.clear();
    emit logsChanged();
    const QString path = QStringLiteral("/api/logs?limit=%1").arg(qBound(1, limit, 100));
    transport_->request(QStringLiteral("logs"), path, QStringLiteral("GET"), accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            logsLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                logs_ = root.value(QStringLiteral("logs")).toArray().toVariantList();
            }
            else logsError_ = QStringLiteral("日志加载失败（%1）").arg(status);
            emit logsChanged();
        });
}

QVariantList AppController::tasks() const { return tasks_; }
bool AppController::tasksLoading() const { return tasksLoading_; }
QString AppController::tasksError() const { return tasksError_; }
void AppController::loadTasks()
{
    if (!transport_ || accessToken_.isEmpty()) return;
    tasksLoading_ = true;
    tasksError_.clear();
    emit tasksChanged();
    transport_->request(QStringLiteral("cron"), QStringLiteral("/api/cron"), QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            tasksLoading_ = false;
            if (status >= 200 && status < 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                tasks_ = root.value(QStringLiteral("data")).toArray().toVariantList();
            }
            else tasksError_ = QStringLiteral("定时任务加载失败（%1）").arg(status);
            emit tasksChanged();
        });
}
void AppController::createTask(const QString &type, const QString &content, const QString &atTime, const QString &weekdays)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    QJsonObject body;
    body[QStringLiteral("schedule_type")] = type;
    body[QStringLiteral("content")] = content.trimmed();
    body[QStringLiteral("at_time")] = atTime.trimmed();
    if (!weekdays.trimmed().isEmpty()) body[QStringLiteral("weekdays")] = weekdays.trimmed();
    tasksLoading_ = true;
    tasksError_.clear();
    emit tasksChanged();
    transport_->request(QStringLiteral("cron"), QStringLiteral("/api/cron"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &json, const QString &) {
            tasksLoading_ = false;
            if (status >= 200 && status < 300) loadTasks();
            else
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                tasksError_ = root.value(QStringLiteral("error")).toString(QStringLiteral("创建失败"));
                emit tasksChanged();
            }
        });
}
void AppController::toggleTask(int id, bool enabled)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    QJsonObject body;
    body[QStringLiteral("enabled")] = enabled;
    transport_->request(QStringLiteral("cron"), QStringLiteral("/api/cron/%1").arg(id), QStringLiteral("PATCH"),
                        accessToken_, deviceId_, body,
        [this](int status, const QString &, const QString &, const QString &) {
            if (status >= 200 && status < 300) loadTasks();
        });
}
void AppController::runTask(int id)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    transport_->request(QStringLiteral("cron"), QStringLiteral("/api/cron/%1/run").arg(id), QStringLiteral("POST"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &json, const QString &) {
            if (status < 200 || status >= 300)
            {
                const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
                tasksError_ = root.value(QStringLiteral("message")).toString(QStringLiteral("运行失败"));
                emit tasksChanged();
            }
        });
}
void AppController::deleteTask(int id)
{
    if (!transport_ || accessToken_.isEmpty()) return;
    transport_->request(QStringLiteral("cron"), QStringLiteral("/api/cron/%1").arg(id), QStringLiteral("DELETE"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &, const QString &, const QString &) {
            if (status >= 200 && status < 300) loadTasks();
        });
}
QString AppController::backendBase() const { return backendBase_; }
bool AppController::alwaysOnTop() const { return alwaysOnTop_; }
bool AppController::compactMode() const { return compactMode_; }
void AppController::toggleAlwaysOnTop()
{
    if (!window_) return;
    alwaysOnTop_ = !alwaysOnTop_;
    Qt::WindowFlags flags = window_->flags();
    if (alwaysOnTop_) flags |= Qt::WindowStaysOnTopHint;
    else flags &= ~Qt::WindowStaysOnTopHint;
    window_->setFlags(flags);
    window_->show();
    emit alwaysOnTopChanged();
}
void AppController::toggleCompactMode()
{
    if (!window_) return;
    compactMode_ = !compactMode_;
    if (compactMode_)
    {
        compactRestoreGeometry_ = window_->geometry();
        window_->setMinimumSize(QSize(360, 480));
        window_->resize(430, 620);
    }
    else
    {
        window_->setMinimumSize(QSize(980, 620));
        if (!compactRestoreGeometry_.isEmpty())
            window_->setGeometry(compactRestoreGeometry_);
    }
    emit compactModeChanged();
}
QString AppController::backendState() const { return backendState_; }
QString AppController::transportMode() const { return transportMode_; }
QString AppController::displayServer() const { return QGuiApplication::platformName(); }
QVariantMap AppController::screenInfo() const { return screenInfo_; }
bool AppController::trayAvailable() const { return trayAvailable_; }
int AppController::firstFrameMs() const { return firstFrameMs_; }
void AppController::setFirstFrameMs(int ms)
{
    if (ms <= 0 || firstFrameMs_ > 0) return;
    firstFrameMs_ = ms;
    emit startupChanged();
}
bool AppController::effectsEnabled() const { return effectsEnabled_; }
void AppController::setEffectsEnabled(bool enabled)
{
    if (effectsEnabled_ == enabled) return;
    effectsEnabled_ = enabled;
    emit startupChanged();
}
void AppController::setTrayAvailable(bool available)
{
    if (trayAvailable_ == available) return;
    trayAvailable_ = available;
    emit trayAvailableChanged();
}
void AppController::updateScreenInfo()
{
    QVariantMap info;
    QScreen *screen = window_ ? window_->screen() : QGuiApplication::primaryScreen();
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (screen)
    {
        info[QStringLiteral("name")] = screen->name();
        info[QStringLiteral("dpr")] = screen->devicePixelRatio();
        info[QStringLiteral("width")] = screen->geometry().width();
        info[QStringLiteral("height")] = screen->geometry().height();
        info[QStringLiteral("logicalDpi")] = screen->logicalDotsPerInch();
        info[QStringLiteral("physicalDpi")] = screen->physicalDotsPerInch();
    }
    if (info != screenInfo_) { screenInfo_ = info; emit screenInfoChanged(); }
}
int AppController::protoPort() const { return protoPort_; }
QVariantMap AppController::featureTransports() const
{
    QVariantMap out;
    for (auto it = featureTransport_.cbegin(); it != featureTransport_.cend(); ++it)
        out.insert(it.key(), it.value());
    return out;
}
QVariantMap AppController::featureTransportInfo(const QString &feature) const
{
    return featureTransport_.value(feature);
}
void AppController::setProtoPort(int port)
{
    if (port <= 0 || port > 65535 || port == protoPort_) return;
    protoPort_ = port;
    settings_.insert(QStringLiteral("client/proto_port"), protoPort_);
    saveSettings();
    emit protoPortChanged();
    emit transportModeChanged();
}

QString AppController::transportEndpoint() const
{
    QUrl url(backendBase_);
    if (transportMode_ == QStringLiteral("Proto"))
        url.setPort(protoPort_);
    return url.toString();
}
namespace {
QString autoStartFile()
{
#ifdef Q_OS_WIN
    const QString appData = qEnvironmentVariable("APPDATA");
    return appData + QStringLiteral("\\Microsoft\\Windows\\Start Menu\\Programs\\Startup\\Hoshinoumi.cmd");
#else
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
        + QStringLiteral("/autostart/hoshinoumi-qt.desktop");
#endif
}
}

bool AppController::autoStart() const
{
    return QFileInfo::exists(autoStartFile());
}

void AppController::setAutoStart(bool enabled)
{
#ifdef Q_OS_WIN
    const QString path = autoStartFile();
    bool ok = true;
    if (enabled)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            ok = false;
        else
        {
            QString exe = QCoreApplication::applicationFilePath();
            exe.replace(QLatin1Char('/'), QLatin1Char('\\'));
            const QByteArray content = QStringLiteral("@echo off\r\nstart \"\" \"%1\"\r\n").arg(exe).toUtf8();
            ok = file.write(content) == content.size();
            file.close();
        }
    }
    else
    {
        ok = !QFileInfo::exists(path) || QFile::remove(path);
    }
    Utils::Out::outMsg("[qt] setAutoStart enabled=" + std::to_string(enabled ? 1 : 0) +
                       " startup=" + std::to_string(ok ? 1 : 0));
    Utils::Out::flush();
    emit autoStartChanged();
#elif defined(Q_OS_UNIX)
    const QString path = autoStartFile();
    bool ok = true;
    if (enabled)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            ok = false;
        else
        {
            const QByteArray content = QStringLiteral(
                "[Desktop Entry]\n"
                "Type=Application\n"
                "Name=Hoshinoumi\n"
                "Exec=\"%1\"\n"
                "X-GNOME-Autostart-enabled=true\n").arg(QCoreApplication::applicationFilePath()).toUtf8();
            ok = file.write(content) == content.size();
            file.close();
        }
    }
    else
    {
        ok = !QFileInfo::exists(path) || QFile::remove(path);
    }
    Utils::Out::outMsg("[qt] setAutoStart enabled=" + std::to_string(enabled ? 1 : 0) +
                       " startup=" + std::to_string(ok ? 1 : 0));
    Utils::Out::flush();
    emit autoStartChanged();
#else
    Q_UNUSED(enabled);
#endif
}

QString AppController::backendHost() const { return backendHost_; }
QString AppController::backendResolved() const { return backendResolved_; }
QString AppController::backendDnsError() const { return backendDnsError_; }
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
bool AppController::needsSetup() const { return needsSetup_; }
QString AppController::settingsPath() const { return settingsFile_; }
QString AppController::realtimeState() const { return realtimeState_; }
QString AppController::lastPush() const { return lastPush_; }
QString AppController::secretBackend() const { return SecretStore::backend(); }
QVariantList AppController::conversations() const { return conversations_; }
int AppController::unreadTotal() const
{
    int total = 0;
    for (const QVariant &item : conversations_)
        total += item.toMap().value(QStringLiteral("unread")).toInt();
    return total;
}
QString AppController::activeTarget() const { return activeTarget_; }
QString AppController::activeConversationName() const { return activeConversationName_; }
QString AppController::activeConversationType() const { return activeConversationType_; }
int AppController::activeMemberCount() const { return activeMemberCount_; }
bool AppController::conversationsLoading() const { return conversationsLoading_; }
QString AppController::conversationsError() const { return conversationsError_; }
QVariantList AppController::messages() const { return messages_; }
bool AppController::messagesLoading() const { return messagesLoading_; }
QString AppController::historyError() const { return historyError_; }
bool AppController::hasMoreHistory() const { return hasMoreHistory_; }
bool AppController::sending() const { return sending_; }
QString AppController::sendError() const { return sendError_; }
QString AppController::recallError() const { return recallError_; }
QString AppController::mediaError() const { return mediaError_; }
QString AppController::mediaNotice() const { return mediaNotice_; }
QVariantList AppController::searchResults() const { return searchResults_; }
QVariantList AppController::groupMembers() const { return groupMembers_; }
bool AppController::groupMembersLoading() const { return groupMembersLoading_; }
bool AppController::recording() const { return recording_; }
QString AppController::recordError() const { return recordError_; }
QVariantList AppController::stickers() const { return stickers_; }

void AppController::setBackendBase(const QString &value)
{
    const QString next = normalizedBase(value);
    if (next.isEmpty() || next == backendBase_)
        return;
    backendBase_ = next;
    settings_.insert(QStringLiteral("client/backend_base"), backendBase_);
    saveSettings();
    emit backendBaseChanged();
    resolveBackendHost();
    if (transport_)
        transport_->setHttpBase(httpBase());
    refreshBackend();
}

void AppController::setWindow(QWindow *window)
{
    window_ = window;
    if (window_)
    {
        restoreWindowGeometry();
        connect(window_, &QWindow::screenChanged, this, [this](QScreen *) {
            updateScreenInfo();
            if (!window_) return;
            QScreen *screen = window_->screen();
            if (screen)
            {
                const QRect avail = screen->availableGeometry();
                QRect geo = window_->geometry();
                if (!avail.intersects(geo))
                {
                    geo.moveCenter(avail.center());
                    window_->setGeometry(geo);
                }
            }
        });
        updateScreenInfo();
    }
#ifdef Q_OS_WIN
    if (window_)
    {
        const HWND hwnd = reinterpret_cast<HWND>(window_->winId());
        const DWORD preference = 2; // DWMWCP_ROUND
        DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                              &preference, sizeof(preference));
    }
#endif
}

void AppController::login(const QString &user, const QString &password, const QString &setupCode)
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

    httpFallbackStarted_ = false;
    protoLoginUser_ = qq;
    protoLoginPassword_ = password;
    protoSetupCode_ = setupCode;
    protoLoginPending_ = true;
    transportMode_ = QStringLiteral("Proto");
    emit transportModeChanged();
    connectProtoTransport();
    QTimer::singleShot(8000, this, [this]() {
        if (protoLoginPending_)
            startHttpLoginFallback();
    });
    return;

    QJsonObject body;
    body[QStringLiteral("user_id")] = qq;
    body[QStringLiteral("password")] = password;
    body[QStringLiteral("device_id")] = deviceId_;
    if (!setupCode.trimmed().isEmpty())
        body[QStringLiteral("setup_code")] = setupCode.trimmed();

    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/login")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("HoshinoumiQt/%1").arg(QString::fromLatin1(kAppVersion)));
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishLogin(reply); });
}

void AppController::finishProtoLogin(const QString &requestId, int status, const QString &error, const QString &dataJson)
{
    if (requestId != protoLoginRequestId_)
        return;
    Utils::Out::outMsg("[login] proto status=" + std::to_string(status) + " data=" + dataJson.toStdString());
    protoLoginRequestId_.clear();
    protoLoginPending_ = false;
    const QJsonObject root = QJsonDocument::fromJson(dataJson.toUtf8()).object();
    if (status < 200 || status >= 300 || !root.value(QStringLiteral("ok")).toBool())
    {
        startHttpLoginFallback();
        return;
    }
    QJsonObject data = root.value(QStringLiteral("data")).toObject();
    if (!data.contains(QStringLiteral("access")))
        data = root;
    accessToken_ = data.value(QStringLiteral("access")).toString();
    transportMode_ = QStringLiteral("Proto");
    emit transportModeChanged();
    httpFallbackStarted_ = false;
    refreshToken_ = data.value(QStringLiteral("refresh")).toString();
    userQq_ = data.value(QStringLiteral("user_id")).toString(protoLoginUser_);
    if (accessToken_.isEmpty())
    {
        authBusy_ = false;
        setAuthState(false, QStringLiteral("Proto 登录未返回 token"));
        return;
    }
    settings_.insert(QStringLiteral("auth/access"), SecretStore::protect(accessToken_));
    settings_.insert(QStringLiteral("auth/refresh"), SecretStore::protect(refreshToken_));
    settings_.insert(QStringLiteral("auth/user_qq"), userQq_);
    saveSettings();
    needsSetup_ = false;
    authBusy_ = false;
    setAuthState(true);
    refreshConversations();
    startRealtime();
}

void AppController::startHttpLoginFallback()
{
    if (httpFallbackStarted_ || accessToken_ != QString())
        return;
    httpFallbackStarted_ = true;
    protoLoginPending_ = false;
    transportMode_ = QStringLiteral("HTTP");
    emit transportModeChanged();
    authBusy_ = true;
    emit authChanged();
    QJsonObject body;
    body[QStringLiteral("user_id")] = protoLoginUser_;
    body[QStringLiteral("password")] = protoLoginPassword_;
    body[QStringLiteral("device_id")] = deviceId_;
    if (!protoSetupCode_.trimmed().isEmpty())
        body[QStringLiteral("setup_code")] = protoSetupCode_.trimmed();
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/login")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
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
        refreshToken_ = data.value(QStringLiteral("refresh")).toString();
        userQq_ = data.value(QStringLiteral("user_id")).toString(pendingUser_);
        if (!accessToken_.isEmpty())
        {
            settings_.insert(QStringLiteral("auth/access"), SecretStore::protect(accessToken_));
            settings_.insert(QStringLiteral("auth/refresh"), SecretStore::protect(refreshToken_));
            settings_.insert(QStringLiteral("auth/user_qq"), userQq_);
            saveSettings();
            needsSetup_ = false;
            authBusy_ = false;
            setAuthState(true);
            refreshConversations();
            startRealtime();
            return;
        }
    }

    authBusy_ = false;
    if (error == QStringLiteral("device_in_use"))
        setAuthState(false, QStringLiteral("该设备已登录其他账号，请先退出当前账号"));
    else if (error == QStringLiteral("password_setup_required"))
    {
        needsSetup_ = true;
        setAuthState(false, QStringLiteral("首次登录：请填写 owner 生成的 setup code，并设置至少 8 位密码"));
    }
    else if (error == QStringLiteral("password_too_short"))
        setAuthState(false, QStringLiteral("密码至少 8 位"));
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
    if (authBusy_ || protoLoginPending_)
        return;
    if (accessToken_.isEmpty())
    {
        setAuthState(false);
        return;
    }
    authBusy_ = true;
    emit authChanged();
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/status")));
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
        connectProtoTransport();
        QTimer::singleShot(500, this, [this]() { refreshConversations(); });
        startRealtime();
        return;
    }
    if (!refreshToken_.isEmpty())
    {
        refreshSession();
        return;
    }
    accessToken_.clear();
    settings_.remove(QStringLiteral("auth/access"));
    saveSettings();
    setAuthState(false);
}

void AppController::refreshSession()
{
    if (refreshToken_.isEmpty())
    {
        accessToken_.clear();
        settings_.remove(QStringLiteral("auth/access"));
        saveSettings();
        setAuthState(false);
        return;
    }
    authBusy_ = true;
    emit authChanged();
    QJsonObject body;
    body[QStringLiteral("refresh")] = refreshToken_;
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/refresh")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishRefresh(reply); });
}

void AppController::finishRefresh(QNetworkReply *reply)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    authBusy_ = false;
    if (status >= 200 && status < 300 && root.value(QStringLiteral("ok")).toBool())
    {
        accessToken_ = data.value(QStringLiteral("access")).toString();
        refreshToken_ = data.value(QStringLiteral("refresh")).toString();
        userQq_ = data.value(QStringLiteral("user_id")).toString(userQq_);
        if (!accessToken_.isEmpty())
        {
            settings_.insert(QStringLiteral("auth/access"), SecretStore::protect(accessToken_));
            settings_.insert(QStringLiteral("auth/refresh"), SecretStore::protect(refreshToken_));
            settings_.insert(QStringLiteral("auth/user_qq"), userQq_);
            saveSettings();
            setAuthState(true);
            refreshConversations();
            startRealtime();
            return;
        }
    }
    accessToken_.clear();
    refreshToken_.clear();
    settings_.remove(QStringLiteral("auth/access"));
    settings_.remove(QStringLiteral("auth/refresh"));
    saveSettings();
    setAuthState(false, QStringLiteral("登录已过期，请重新登录"));
}

void AppController::logout()
{
    stopRealtime();
    if (!accessToken_.isEmpty())
    {
        QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/logout")));
        request.setRawHeader("Authorization", authHeader().toUtf8());
        request.setRawHeader("x-device-id", deviceId_.toUtf8());
        QNetworkReply *reply = network_->post(request, QByteArray("{}"));
        connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
    }
    accessToken_.clear();
    refreshToken_.clear();
    settings_.remove(QStringLiteral("auth/access"));
    settings_.remove(QStringLiteral("auth/refresh"));
    settings_.remove(QStringLiteral("auth/user_qq"));
    saveSettings();
    userQq_.clear();
    conversations_.clear();
    activeTarget_.clear();
    activeConversationName_.clear();
    activeConversationType_.clear();
    activeMemberCount_ = 0;
    messages_.clear();
    searchResults_.clear();
    emit searchResultsChanged();
    recallError_.clear();
    mediaError_.clear();
    hasMoreHistory_ = false;
    oldestMessageId_ = 0;
    emit messagesChanged();
    needsSetup_ = false;
    emit conversationsChanged();
    setAuthState(false, QStringLiteral("已退出登录"));
}

void AppController::refreshConversations()
{
    if (!loggedIn_ || accessToken_.isEmpty() || conversationsLoading_ || !transport_)
        return;
    conversationsLoading_ = true;
    conversationsError_.clear();
    emit conversationsChanged();
    QJsonObject empty;
    transport_->request(QStringLiteral("conversations"), QStringLiteral("/api/conversations"),
                        QStringLiteral("GET"), accessToken_, deviceId_, empty,
        [this](int status, const QString &error, const QString &json, const QString &transport) {
            conversationsLoading_ = false;
            Q_UNUSED(error);
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            if (status < 200 || status >= 300 || !root.value(QStringLiteral("ok")).toBool())
            {
                conversationsError_ = QStringLiteral("会话加载失败（%1）").arg(status);
                backendOnline_ = false;
                backendState_ = QStringLiteral("接口异常（%1）").arg(status);
                emit conversationsChanged();
                emit backendStateChanged();
                return;
            }
            conversations_.clear();
            const QJsonArray rows = root.value(QStringLiteral("data")).toArray();
            for (const QJsonValue &value : rows)
            {
                const QJsonObject row = value.toObject();
                QVariantMap item;
                item[QStringLiteral("target_id")] = row.value(QStringLiteral("target_id")).toString();
                item[QStringLiteral("name")] = row.value(QStringLiteral("name")).toString(row.value(QStringLiteral("target_id")).toString());
                item[QStringLiteral("type")] = row.value(QStringLiteral("type")).toString(QStringLiteral("private"));
                item[QStringLiteral("last_message")] = row.value(QStringLiteral("last_message")).toString();
                item[QStringLiteral("updated_at")] = row.value(QStringLiteral("updated_at")).toString();
                item[QStringLiteral("unread")] = row.value(QStringLiteral("unread")).toInt();
                item[QStringLiteral("member_count")] = row.value(QStringLiteral("member_count")).toInt();
                conversations_.append(item);
            }
            transportMode_ = transport;
            emit transportModeChanged();
            conversationsError_.clear();
            backendOnline_ = true;
            backendState_ = QStringLiteral("已连接");
            emit conversationsChanged();
            emit backendStateChanged();
            if (activeTarget_.isEmpty() && !conversations_.isEmpty())
                selectConversation(conversations_.first().toMap().value(QStringLiteral("target_id")).toString());
        });
}

void AppController::selectConversation(const QString &target)
{
    if (target.isEmpty())
        return;
    activeTarget_ = target;
    clearSearch();
    groupMembers_.clear();
    emit groupMembersChanged();
    activeConversationName_.clear();
    activeConversationType_.clear();
    activeMemberCount_ = 0;
    for (const QVariant &value : conversations_)
    {
        const QVariantMap row = value.toMap();
        if (row.value(QStringLiteral("target_id")).toString() == target)
        {
            activeConversationName_ = row.value(QStringLiteral("name")).toString();
            activeConversationType_ = row.value(QStringLiteral("type")).toString();
            activeMemberCount_ = row.value(QStringLiteral("member_count")).toInt();
            break;
        }
    }
    emit activeConversationChanged();
    loadHistory(target);
}

void AppController::loadHistory(const QString &target, bool older)
{
    if (!loggedIn_ || accessToken_.isEmpty() || target.isEmpty() || messagesLoading_ || !transport_)
        return;
    messagesLoading_ = true;
    historyError_.clear();
    searchResults_.clear();
    emit searchResultsChanged();
    emit messagesChanged();
    QString path = QStringLiteral("/api/history?target_id=") + QString::fromLatin1(QUrl::toPercentEncoding(target))
                 + QStringLiteral("&limit=50");
    if (older && oldestMessageId_ > 0)
        path += QStringLiteral("&before=") + QString::number(oldestMessageId_);
    transport_->request(QStringLiteral("history"), path, QStringLiteral("GET"),
                        accessToken_, deviceId_, QJsonObject(),
        [this, target, older](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(transport);
            messagesLoading_ = false;
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            if (status < 200 || status >= 300 || !root.value(QStringLiteral("ok")).toBool()) {
                historyError_ = QStringLiteral("历史加载失败（%1）").arg(status);
                emit messagesChanged();
                return;
            }
            const QJsonArray rows = root.value(QStringLiteral("data")).toArray();
            QVariantList loaded;
            for (const QJsonValue &value : rows) {
                const QJsonObject row = value.toObject();
                QVariantMap item;
                item[QStringLiteral("id")] = row.value(QStringLiteral("id")).toVariant();
                item[QStringLiteral("role")] = row.value(QStringLiteral("role")).toString();
                item[QStringLiteral("content")] = row.value(QStringLiteral("content")).toString();
                item[QStringLiteral("created_at")] = row.value(QStringLiteral("created_at")).toString();
                item[QStringLiteral("kind")] = row.value(QStringLiteral("kind")).toString();
                item[QStringLiteral("recalled")] = row.value(QStringLiteral("recalled")).toBool();
                item[QStringLiteral("recall_notice")] = row.value(QStringLiteral("recall_notice")).toString();
                item[QStringLiteral("image_url")] = row.value(QStringLiteral("image_url")).toString();
                item[QStringLiteral("audio_url")] = row.value(QStringLiteral("audio_url")).toString();
                loaded.append(item);
                if (row.value(QStringLiteral("role")).toString() == QStringLiteral("user"))
                    lastSeq_ = qMax(lastSeq_, row.value(QStringLiteral("id")).toInt());
            }
            if (older) { QVariantList merged = loaded; merged.append(messages_); messages_ = merged; }
            else { messages_ = loaded; lastSeq_ = 0; for (const QVariant &value : messages_) lastSeq_ = qMax(lastSeq_, value.toMap().value(QStringLiteral("id")).toInt()); }
            if (!loaded.isEmpty()) oldestMessageId_ = loaded.first().toMap().value(QStringLiteral("id")).toInt();
            hasMoreHistory_ = root.value(QStringLiteral("has_more")).toBool();
            emit messagesChanged();
            if (!older) markConversationRead(target, lastSeq_);
        });
}

void AppController::loadOlderHistory()
{
    if (!activeTarget_.isEmpty() && hasMoreHistory_)
        loadHistory(activeTarget_, true);
}

void AppController::recoverStream()
{
    if (streamJob_.isEmpty())
    {
        streamPollTimer_.stop();
        return;
    }
    if (++streamPollAttempts_ > 60)
    {
        streamPollTimer_.stop();
        sending_ = false;
        streamJob_.clear();
        sendError_ = QStringLiteral("回复生成超时，请重试");
        emit messagesChanged();
        emit sendStateChanged();
        return;
    }
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/chat/stream/%1").arg(streamJob_)));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        if (root.isEmpty())
            return;
        const QString text = root.value(QStringLiteral("text")).toString();
        for (int i = 0; i < messages_.size(); ++i)
        {
            QVariantMap item = messages_.at(i).toMap();
            if (item.value(QStringLiteral("id")).toString() == QStringLiteral("stream-") + streamJob_)
            {
                item[QStringLiteral("content")] = text;
                if (root.value(QStringLiteral("done")).toBool())
                    item[QStringLiteral("pending")] = false;
                messages_[i] = item;
                emit messagesChanged();
                break;
            }
        }
        if (root.value(QStringLiteral("done")).toBool())
        {
            const QString error = root.value(QStringLiteral("error")).toString();
            if (!error.isEmpty())
                sendError_ = error;
            sending_ = false;
            streamPollTimer_.stop();
            streamJob_.clear();
            emit sendStateChanged();
            loadHistory(activeTarget_);
        }
    });
}

void AppController::markConversationRead(const QString &target, int lastReadId)
{
    if (target.isEmpty() || lastReadId <= 0 || accessToken_.isEmpty() || !transport_)
        return;
    QJsonObject body;
    body[QStringLiteral("target_id")] = target;
    body[QStringLiteral("last_read_id")] = lastReadId;
    transport_->request(QStringLiteral("read"), QStringLiteral("/api/read"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this, target](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(json); Q_UNUSED(transport);
            if (status < 200 || status >= 300) return;
            for (int i = 0; i < conversations_.size(); ++i) {
                QVariantMap item = conversations_.at(i).toMap();
                if (item.value(QStringLiteral("target_id")).toString() == target) {
                    item[QStringLiteral("unread")] = 0;
                    conversations_[i] = item;
                    emit conversationsChanged();
                    break;
                }
            }
        });
}

void AppController::recallMessage(const QString &messageId)
{
    if (messageId.isEmpty() || accessToken_.isEmpty() || !transport_)
        return;
    recallError_.clear();
    const QString path = QStringLiteral("/api/messages/%1/recall").arg(messageId);
    transport_->request(QStringLiteral("recall"), path, QStringLiteral("POST"),
                        accessToken_, deviceId_, QJsonObject(),
        [this](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(json); Q_UNUSED(transport);
            if (status >= 200 && status < 300)
                loadHistory(activeTarget_);
            else
            {
                recallError_ = QStringLiteral("撤回失败（%1）").arg(status);
                emit messagesChanged();
            }
        });
}

QString AppController::saveMediaFile(const QString &dataUrl, const QString &kind)
{
    if (!dataUrl.startsWith(QStringLiteral("data:")) || !dataUrl.contains(QStringLiteral(",")))
    {
        mediaError_ = QStringLiteral("媒体数据无效");
        emit sendStateChanged();
        return QString();
    }
    const int comma = dataUrl.indexOf(QLatin1Char(','));
    const QString header = dataUrl.left(comma);
    const QByteArray bytes = QByteArray::fromBase64(dataUrl.mid(comma + 1).toLatin1());
    if (bytes.isEmpty())
    {
        mediaError_ = QStringLiteral("媒体数据为空");
        emit sendStateChanged();
        return QString();
    }
    QString ext = QStringLiteral("png");
    if (header.contains(QStringLiteral("jpeg"))) ext = QStringLiteral("jpg");
    else if (header.contains(QStringLiteral("webp"))) ext = QStringLiteral("webp");
    else if (header.contains(QStringLiteral("gif"))) ext = QStringLiteral("gif");
    else if (header.contains(QStringLiteral("webm"))) ext = QStringLiteral("webm");
    else if (header.contains(QStringLiteral("ogg"))) ext = QStringLiteral("ogg");
    else if (header.contains(QStringLiteral("mpeg"))) ext = QStringLiteral("mp3");
    else if (header.contains(QStringLiteral("wav"))) ext = QStringLiteral("wav");
    else if (kind == QStringLiteral("voice")) ext = QStringLiteral("webm");
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath();
    QDir targetDir(dir + QStringLiteral("/Hoshinoumi"));
    if (!targetDir.exists() && !targetDir.mkpath(QStringLiteral(".")))
    {
        mediaError_ = QStringLiteral("无法创建下载目录");
        emit sendStateChanged();
        return QString();
    }
    const QString path = targetDir.filePath(QStringLiteral("hoshinoumi-%1.%2")
        .arg(QDateTime::currentMSecsSinceEpoch()).arg(ext));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) < 0)
    {
        mediaError_ = QStringLiteral("写入媒体文件失败");
        emit sendStateChanged();
        return QString();
    }
    file.close();
    mediaError_.clear();
    return path;
}

void AppController::downloadMedia(const QString &dataUrl, const QString &kind)
{
    const QString path = saveMediaFile(dataUrl, kind);
    if (path.isEmpty())
        return;
    mediaNotice_ = QStringLiteral("已下载：%1").arg(path);
    emit mediaNoticeChanged();
    mediaNoticeTimer_.start(5000);
    emit sendStateChanged();
}

void AppController::openMedia(const QString &dataUrl, const QString &kind)
{
    const QString path = saveMediaFile(dataUrl, kind);
    if (path.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    mediaNotice_ = QStringLiteral("已用系统应用打开");
    emit mediaNoticeChanged();
    mediaNoticeTimer_.start(3000);
}

void AppController::shareMedia(const QString &dataUrl, const QString &kind)
{
    const QString path = saveMediaFile(dataUrl, kind);
    if (path.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(path);
    mediaNotice_ = QStringLiteral("文件路径已复制");
    emit mediaNoticeChanged();
    mediaNoticeTimer_.start(3000);
}

QString AppController::readDataUrl(const QUrl &fileUrl, const QString &kind)
{
    const QString path = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        mediaError_ = QStringLiteral("无法读取文件");
        emit sendStateChanged();
        return QString();
    }
    const QByteArray bytes = file.read(4 * 1024 * 1024 + 1);
    if (bytes.isEmpty() || bytes.size() > 4 * 1024 * 1024)
    {
        mediaError_ = QStringLiteral("文件不能超过 4MB");
        emit sendStateChanged();
        return QString();
    }
    QString mime = QStringLiteral("application/octet-stream");
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QStringLiteral("png")) mime = QStringLiteral("image/png");
    else if (suffix == QStringLiteral("jpg") || suffix == QStringLiteral("jpeg")) mime = QStringLiteral("image/jpeg");
    else if (suffix == QStringLiteral("webp")) mime = QStringLiteral("image/webp");
    else if (suffix == QStringLiteral("gif")) mime = QStringLiteral("image/gif");
    else if (suffix == QStringLiteral("webm")) mime = QStringLiteral("audio/webm");
    else if (suffix == QStringLiteral("ogg")) mime = QStringLiteral("audio/ogg");
    else if (suffix == QStringLiteral("mp3")) mime = QStringLiteral("audio/mpeg");
    else if (suffix == QStringLiteral("m4a")) mime = QStringLiteral("audio/mp4");
    else if (suffix == QStringLiteral("wav")) mime = QStringLiteral("audio/wav");
    Q_UNUSED(kind);
    return QStringLiteral("data:") + mime + QStringLiteral(";base64,") + QString::fromLatin1(bytes.toBase64());
}

void AppController::toggleRecording()
{
    recordError_.clear();
    if (recording_)
    {
        recording_ = false;
        recordTimer_.stop();
        if (audioSource_)
            audioSource_->stop();
        QByteArray pcm;
        if (audioBuffer_)
        {
            pcm = audioBuffer_->data();
            audioBuffer_->close();
            audioBuffer_->deleteLater();
            audioBuffer_ = nullptr;
        }
        if (audioSource_)
        {
            audioSource_->deleteLater();
            audioSource_ = nullptr;
        }
        emit recordingChanged();
        if (pcm.isEmpty())
        {
            recordError_ = QStringLiteral("没有录到声音");
            emit recordingChanged();
            return;
        }
        const quint32 dataSize = static_cast<quint32>(pcm.size());
        QByteArray wav;
        wav.reserve(44 + pcm.size());
        auto put32 = [&wav](quint32 v) { wav.append(char(v & 0xff)); wav.append(char((v >> 8) & 0xff)); wav.append(char((v >> 16) & 0xff)); wav.append(char((v >> 24) & 0xff)); };
        auto put16 = [&wav](quint16 v) { wav.append(char(v & 0xff)); wav.append(char((v >> 8) & 0xff)); };
        wav.append("RIFF", 4); put32(36 + dataSize); wav.append("WAVEfmt ", 8);
        put32(16); put16(1); put16(1); put32(16000); put32(32000); put16(2); put16(16);
        wav.append("data", 4); put32(dataSize); wav.append(pcm);
        const QString dataUrl = QStringLiteral("data:audio/wav;base64,") + QString::fromLatin1(wav.toBase64());
        sendAttachment(QStringLiteral("voice"), dataUrl, QString());
        return;
    }

    const QAudioDevice device = QMediaDevices::defaultAudioInput();
    if (device.isNull())
    {
        recordError_ = QStringLiteral("没有可用的麦克风");
        emit recordingChanged();
        return;
    }
    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(format))
        format = device.preferredFormat();
    audioBuffer_ = new QBuffer(this);
    audioBuffer_->open(QIODevice::WriteOnly);
    audioSource_ = new QAudioSource(device, format, this);
    audioSource_->start(audioBuffer_);
    recording_ = true;
    recordTimer_.start(60000);
    emit recordingChanged();
}

void AppController::sendImageFile(const QUrl &fileUrl)
{
    sendAttachment(QStringLiteral("image"), readDataUrl(fileUrl, QStringLiteral("image")), QString());
}

void AppController::sendAudioFile(const QUrl &fileUrl)
{
    sendAttachment(QStringLiteral("voice"), readDataUrl(fileUrl, QStringLiteral("voice")), QString());
}

void AppController::sendAttachment(const QString &kind, const QString &dataUrl, const QString &localUrl)
{
    Q_UNUSED(localUrl);
    if (dataUrl.isEmpty() || activeTarget_.isEmpty() || sending_)
        return;
    QVariantMap optimistic;
    optimistic[QStringLiteral("id")] = QStringLiteral("local-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    optimistic[QStringLiteral("role")] = QStringLiteral("user");
    optimistic[QStringLiteral("content")] = kind == QStringLiteral("voice") ? QStringLiteral("[语音]") : (kind == QStringLiteral("sticker") ? QStringLiteral("[表情包]") : QStringLiteral("[图片]"));
    optimistic[QStringLiteral("kind")] = kind;
    optimistic[QStringLiteral("image_url")] = kind == QStringLiteral("voice") ? QString() : dataUrl;
    optimistic[QStringLiteral("audio_url")] = kind == QStringLiteral("voice") ? dataUrl : QString();
    optimistic[QStringLiteral("created_at")] = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    optimistic[QStringLiteral("pending")] = true;
    messages_.append(optimistic);
    emit messagesChanged();

    sending_ = true;
    sendError_.clear();
    mediaError_.clear();
    emit sendStateChanged();

    QJsonObject body;
    body[QStringLiteral("target_id")] = activeTarget_;
    body[QStringLiteral("message")] = QString();
    body[QStringLiteral("client_message_id")] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString mediaField = kind == QStringLiteral("voice") ? QStringLiteral("audio") : (kind == QStringLiteral("sticker") ? QStringLiteral("sticker") : QStringLiteral("image"));
    body[mediaField] = dataUrl;
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/chat")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        sending_ = false;
        if (status >= 200 && status < 300)
        {
            emit sendStateChanged();
            loadHistory(activeTarget_);
            return;
        }
        messages_.removeLast();
        mediaError_ = QStringLiteral("媒体发送失败（%1）").arg(status);
        emit messagesChanged();
        emit sendStateChanged();
    });
}

void AppController::sendText(const QString &text)
{
    const QString content = text.trimmed();
    if (content.isEmpty())
        return;
    if (activeTarget_.isEmpty())
    {
        sendError_ = QStringLiteral("请先选择会话");
        emit sendStateChanged();
        return;
    }
    if (sending_)
        return;

    const QString localId = QStringLiteral("local-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    QVariantMap optimistic;
    optimistic[QStringLiteral("id")] = localId;
    optimistic[QStringLiteral("role")] = QStringLiteral("user");
    optimistic[QStringLiteral("content")] = content;
    optimistic[QStringLiteral("created_at")] = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    optimistic[QStringLiteral("pending")] = true;
    messages_.append(optimistic);
    emit messagesChanged();

    sending_ = true;
    sendError_.clear();
    emit sendStateChanged();

    streamUserLocalId_ = localId;
    QJsonObject body;
    body[QStringLiteral("target_id")] = activeTarget_;
    body[QStringLiteral("message")] = content;
    body[QStringLiteral("client_message_id")] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    transport_->request(QStringLiteral("send"), QStringLiteral("/api/chat/stream"), QStringLiteral("POST"),
                        accessToken_, deviceId_, body,
        [this, localId](int status, const QString &error, const QString &json, const QString &transport) {
            Q_UNUSED(error); Q_UNUSED(transport);
            const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
            streamJob_ = root.value(QStringLiteral("job_id")).toString();
            if (status < 200 || status >= 300 || streamJob_.isEmpty())
            {
                sending_ = false;
                streamPollTimer_.stop();
                for (int i = 0; i < messages_.size(); ++i)
                {
                    QVariantMap item = messages_.at(i).toMap();
                    if (item.value(QStringLiteral("id")).toString() == localId)
                    {
                        item[QStringLiteral("pending")] = false;
                        item[QStringLiteral("failed")] = true;
                        messages_[i] = item;
                        break;
                    }
                }
                sendError_ = QStringLiteral("流式发送失败（%1）").arg(status);
                emit messagesChanged();
                emit sendStateChanged();
                return;
            }
            streamPollAttempts_ = 0;
            streamPollTimer_.start();
            QVariantMap partial;
            partial[QStringLiteral("id")] = QStringLiteral("stream-") + streamJob_;
            partial[QStringLiteral("role")] = QStringLiteral("assistant");
            partial[QStringLiteral("content")] = QString();
            partial[QStringLiteral("created_at")] = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            partial[QStringLiteral("pending")] = true;
            messages_.append(partial);
            emit messagesChanged();
        });
}

QString AppController::stickerCacheDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/stickers");
    QDir().mkpath(dir);
    return dir;
}

QString AppController::stickerCachePath(const QUrl &url) const
{
    const QByteArray hash = QCryptographicHash::hash(url.toString().toUtf8(), QCryptographicHash::Sha1).toHex();
    QString suffix = url.fileName();
    const int dot = suffix.lastIndexOf(QLatin1Char('.'));
    suffix = dot >= 0 ? suffix.mid(dot) : QStringLiteral(".img");
    if (suffix.size() > 6) suffix = QStringLiteral(".img");
    return stickerCacheDir() + QLatin1Char('/') + QString::fromLatin1(hash) + suffix;
}

void AppController::cleanupStickerCache()
{
    const QDateTime cutoff = QDateTime::currentDateTime().addDays(-30);
    const QDir dir(stickerCacheDir());
    for (const QFileInfo &file : dir.entryInfoList(QDir::Files, QDir::Time))
    {
        if (file.lastModified() < cutoff)
            QFile::remove(file.absoluteFilePath());
    }
}

void AppController::loadStickers()
{
    if (accessToken_.isEmpty())
        return;
    cleanupStickerCache();
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/stickers")));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        stickers_.clear();
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray rows = root.value(QStringLiteral("data")).toArray();
        for (const QJsonValue &value : rows)
        {
            const QJsonObject row = value.toObject();
            const QString remote = row.value(QStringLiteral("url")).toString();
            if (remote.isEmpty()) continue;
            QVariantMap item;
            item[QStringLiteral("id")] = row.value(QStringLiteral("id")).toString();
            item[QStringLiteral("remote_url")] = remote;
            item[QStringLiteral("tags")] = row.value(QStringLiteral("tags")).toString();
            const QUrl url(remote);
            const QString cached = (url.isLocalFile() || remote.startsWith(QStringLiteral("data:"))) ? QString() : stickerCachePath(url);
            if (!cached.isEmpty() && QFileInfo::exists(cached) && QFileInfo(cached).lastModified() > QDateTime::currentDateTime().addDays(-30))
                item[QStringLiteral("url")] = QUrl::fromLocalFile(cached).toString();
            else
                item[QStringLiteral("url")] = remote;
            stickers_.append(item);
            if (!cached.isEmpty() && !QFileInfo::exists(cached))
            {
                const QString id = item.value(QStringLiteral("id")).toString();
                QNetworkReply *download = network_->get(QNetworkRequest(url));
                connect(download, &QNetworkReply::finished, this, [this, download, remote, cached, id]() {
                    download->deleteLater();
                    if (download->error() == QNetworkReply::NoError)
                    {
                        QSaveFile file(cached);
                        if (file.open(QIODevice::WriteOnly) && file.write(download->readAll()) >= 0)
                            file.commit();
                    }
                    for (int i = 0; i < stickers_.size(); ++i)
                    {
                        QVariantMap item = stickers_.at(i).toMap();
                        if (item.value(QStringLiteral("remote_url")).toString() == remote)
                        {
                            item[QStringLiteral("url")] = QUrl::fromLocalFile(cached).toString();
                            stickers_[i] = item;
                            emit stickersChanged();
                            break;
                        }
                    }
                });
            }
        }
        emit stickersChanged();
    });
}

void AppController::redownloadStickers()
{
    const QDir dir(stickerCacheDir());
    for (const QFileInfo &file : dir.entryInfoList(QDir::Files))
        QFile::remove(file.absoluteFilePath());
    loadStickers();
}

void AppController::sendSticker(const QString &dataUrl)
{
    sendAttachment(QStringLiteral("sticker"), dataUrl, QString());
}

void AppController::loadGroupMembers()
{
    if (activeTarget_.isEmpty() || activeConversationType_ != QStringLiteral("group") || groupMembersLoading_)
        return;
    groupMembersLoading_ = true;
    emit groupMembersChanged();
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/groups")));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        groupMembersLoading_ = false;
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        groupMembers_.clear();
        const QJsonArray groups = root.value(QStringLiteral("data")).toArray();
        for (const QJsonValue &value : groups)
        {
            const QJsonObject group = value.toObject();
            if (group.value(QStringLiteral("id")).toString() != activeTarget_)
                continue;
            const QJsonArray members = group.value(QStringLiteral("members")).toArray();
            for (const QJsonValue &member : members)
            {
                QVariantMap row;
                const QString id = member.toString();
                row[QStringLiteral("id")] = id;
                row[QStringLiteral("name")] = id;
                groupMembers_.append(row);
            }
            break;
        }
        emit groupMembersChanged();
    });
}

void AppController::retryFailed(const QString &messageId)
{
    for (int i = 0; i < messages_.size(); ++i)
    {
        QVariantMap item = messages_.at(i).toMap();
        if (item.value(QStringLiteral("id")).toString() != messageId || !item.value(QStringLiteral("failed")).toBool())
            continue;
        const QString content = item.value(QStringLiteral("content")).toString();
        messages_.removeAt(i);
        emit messagesChanged();
        sendText(content);
        return;
    }
}

void AppController::searchMessages(const QString &query)
{
    const QString needle = query.trimmed();
    if (needle.isEmpty())
    {
        clearSearch();
        return;
    }
    QUrl url(httpBase() + QStringLiteral("/api/search"));
    QUrlQuery params;
    params.addQueryItem(QStringLiteral("q"), needle);
    params.addQueryItem(QStringLiteral("limit"), QStringLiteral("50"));
    url.setQuery(params);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        searchResults_.clear();
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray rows = root.value(QStringLiteral("data")).toArray();
        for (const QJsonValue &value : rows)
        {
            const QJsonObject row = value.toObject();
            QVariantMap item;
            item[QStringLiteral("id")] = row.value(QStringLiteral("id")).toVariant();
            item[QStringLiteral("target_id")] = row.value(QStringLiteral("target_id")).toString();
            QString targetName = item.value(QStringLiteral("target_id")).toString();
            for (const QVariant &convValue : conversations_)
            {
                const QVariantMap conv = convValue.toMap();
                if (conv.value(QStringLiteral("target_id")).toString() == targetName)
                {
                    const QString convName = conv.value(QStringLiteral("name")).toString();
                    if (!convName.isEmpty())
                        targetName = convName;
                    break;
                }
            }
            item[QStringLiteral("target_name")] = targetName;
            item[QStringLiteral("role")] = row.value(QStringLiteral("role")).toString();
            item[QStringLiteral("content")] = row.value(QStringLiteral("content")).toString();
            item[QStringLiteral("created_at")] = row.value(QStringLiteral("created_at")).toString();
            searchResults_.append(item);
        }
        emit searchResultsChanged();
    });
}

void AppController::clearSearch()
{
    if (searchResults_.isEmpty())
        return;
    searchResults_.clear();
    emit searchResultsChanged();
}

QString AppController::eventBase() const
{
    QUrl url(httpBase());
    if (url.port() == 27005)
        url.setPort(27006);
    url.setPath(QStringLiteral("/events"));
    return url.toString();
}

void AppController::startRealtime()
{
    if (!loggedIn_ || accessToken_.isEmpty())
        return;
    if (streamReply_)
        return;
    if (endpointId_ <= 0 || endpointToken_.isEmpty())
    {
        registerEndpoint();
        return;
    }
    openEventStream();
}

void AppController::stopRealtime()
{
    streamRetry_.stop();
    if (streamReply_)
    {
        QNetworkReply *reply = streamReply_;
        streamReply_ = nullptr;
        reply->abort();
        reply->deleteLater();
    }
    streamBuffer_.clear();
    realtimeState_ = QStringLiteral("未连接");
    emit realtimeChanged();
}

void AppController::registerEndpoint()
{
    if (accessToken_.isEmpty())
        return;
    realtimeState_ = QStringLiteral("注册中");
    emit realtimeChanged();
    QJsonObject body;
    body[QStringLiteral("name")] = QStringLiteral("qt-%1-%2").arg(deviceId_.left(8), QUuid::createUuid().toString(QUuid::WithoutBraces).left(4));
    body[QStringLiteral("kind")] = QStringLiteral("qt");
    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/endpoints")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishRegister(reply); });
}

void AppController::finishRegister(QNetworkReply *reply)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonObject endpoint = root.value(QStringLiteral("endpoint")).toObject();
    endpointId_ = endpoint.value(QStringLiteral("id")).toInt();
    endpointToken_ = root.value(QStringLiteral("token")).toString();
    if (status >= 200 && status < 300 && endpointId_ > 0 && !endpointToken_.isEmpty())
    {
        afterId_ = 0;
        settings_.insert(QStringLiteral("realtime/endpoint_id"), endpointId_);
        settings_.insert(QStringLiteral("realtime/endpoint_token"), endpointToken_);
        settings_.insert(QStringLiteral("realtime/after_id"), 0);
        saveSettings();
        openEventStream();
        return;
    }
    realtimeState_ = QStringLiteral("实时未连接");
    emit realtimeChanged();
    scheduleRealtimeRetry();
}

void AppController::openEventStream()
{
    if (!loggedIn_ || endpointId_ <= 0 || endpointToken_.isEmpty())
        return;
    QUrl url(eventBase());
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("endpoint_id"), QString::number(endpointId_));
    query.addQueryItem(QStringLiteral("endpoint_token"), endpointToken_);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "text/event-stream");
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    streamBuffer_.clear();
    realtimeState_ = QStringLiteral("连接中");
    emit realtimeChanged();
    streamReply_ = network_->get(request);
    connect(streamReply_, &QNetworkReply::readyRead, this, &AppController::readEventStream);
    connect(streamReply_, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = streamReply_;
        streamReply_ = nullptr;
        if (reply)
        {
            reply->deleteLater();
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status == 401 || status == 403)
            {
                endpointId_ = 0;
                endpointToken_.clear();
                settings_.remove(QStringLiteral("realtime/endpoint_id"));
                settings_.remove(QStringLiteral("realtime/endpoint_token"));
                saveSettings();
            }
        }
        realtimeState_ = QStringLiteral("已断开");
        emit realtimeChanged();
        scheduleRealtimeRetry();
    });
    realtimeState_ = QStringLiteral("已连接");
    emit realtimeChanged();
}

void AppController::readEventStream()
{
    if (!streamReply_)
        return;
    streamBuffer_.append(streamReply_->readAll());
    int boundary = streamBuffer_.indexOf("\n\n");
    while (boundary >= 0)
    {
        const QByteArray block = streamBuffer_.left(boundary);
        streamBuffer_.remove(0, boundary + 2);
        if (block.contains("event: chat_delta"))
        {
            const int dataAt = block.indexOf("data:");
            if (dataAt >= 0)
            {
                const QString payload = block.mid(dataAt + 5).trimmed();
                const QJsonObject data = QJsonDocument::fromJson(payload.toUtf8()).object();
                if (!data.isEmpty() && streamJob_.isEmpty())
                {
                    // fallback: ignore delta if no active job
                }
                else if (!data.isEmpty())
                {
                    const QString job = data.value(QStringLiteral("job_id")).toString();
                    if (job != streamJob_)
                        continue;
                    for (int i = 0; i < messages_.size(); ++i)
                    {
                        QVariantMap item = messages_.at(i).toMap();
                        if (item.value(QStringLiteral("id")).toString() == QStringLiteral("stream-") + job)
                        {
                            item[QStringLiteral("content")] = data.value(QStringLiteral("text")).toString();
                            if (data.value(QStringLiteral("done")).toBool())
                                item[QStringLiteral("pending")] = false;
                            messages_[i] = item;
                            emit messagesChanged();
                            break;
                        }
                    }
                    if (data.value(QStringLiteral("done")).toBool())
                    {
                        const QString error = data.value(QStringLiteral("error")).toString();
                        if (!error.isEmpty())
                            sendError_ = error;
                        sending_ = false;
                        streamPollTimer_.stop();
                        streamJob_.clear();
                        emit sendStateChanged();
                        loadHistory(activeTarget_);
                    }
                }
            }
        }
        else if (block.contains("event: refresh"))
        {
            refreshConversations();
            if (!activeTarget_.isEmpty())
                loadHistory(activeTarget_);
        }
        else if (block.contains("event: ready"))
        {
            fetchDelivery();
            recoverStream();
        }
        else if (block.contains("event: messages"))
            fetchDelivery();
        boundary = streamBuffer_.indexOf("\n\n");
    }
}

void AppController::fetchDelivery()
{
    if (deliveryBusy_ || endpointId_ <= 0 || endpointToken_.isEmpty())
        return;
    deliveryBusy_ = true;
    QUrl url(httpBase() + QStringLiteral("/api/endpoints/%1/messages").arg(endpointId_));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("after_id"), QString::number(afterId_));
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("50"));
    query.addQueryItem(QStringLiteral("endpoint_token"), endpointToken_);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", authHeader().toUtf8());
    request.setRawHeader("x-device-id", deviceId_.toUtf8());
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { finishDelivery(reply); });
}

void AppController::finishDelivery(QNetworkReply *reply)
{
    reply->deleteLater();
    deliveryBusy_ = false;
    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonArray messages = root.value(QStringLiteral("messages")).toArray();
    for (const QJsonValue &value : messages)
    {
        const QJsonObject row = value.toObject();
        const int rowId = row.value(QStringLiteral("id")).toInt();
        afterId_ = qMax(afterId_, rowId);
        const QJsonObject payload = QJsonDocument::fromJson(row.value(QStringLiteral("payload_json")).toString().toUtf8()).object();
        const QString text = payload.value(QStringLiteral("text")).toString();
        if (!text.isEmpty())
        {
            lastPush_ = text;
            emit notificationRequested(QStringLiteral("Hoshinoumi"), text);
        }
        QJsonObject ack;
        ack[QStringLiteral("message_id")] = row.value(QStringLiteral("message_id")).toString();
        ack[QStringLiteral("endpoint_token")] = endpointToken_;
        QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/api/endpoints/%1/ack").arg(endpointId_)));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        request.setRawHeader("Authorization", authHeader().toUtf8());
        request.setRawHeader("x-device-id", deviceId_.toUtf8());
        QNetworkReply *ackReply = network_->post(request, QJsonDocument(ack).toJson(QJsonDocument::Compact));
        connect(ackReply, &QNetworkReply::finished, ackReply, &QNetworkReply::deleteLater);
    }
    settings_.insert(QStringLiteral("realtime/after_id"), afterId_);
    saveSettings();
    emit realtimeChanged();
}

void AppController::scheduleRealtimeRetry()
{
    if (!loggedIn_)
        return;
    streamRetry_.start(5000);
}

void AppController::clearPush()
{
    lastPush_.clear();
    emit realtimeChanged();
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

    QNetworkRequest request(QUrl(httpBase() + QStringLiteral("/readyz")));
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
    const bool healthOk = error.isEmpty() && httpStatus >= 200 && httpStatus < 300;
    const bool apiDegraded = !conversationsError_.isEmpty();
    const bool ok = healthOk && !apiDegraded;
    const QString state = !healthOk ? QStringLiteral("未连接")
                        : (apiDegraded ? QStringLiteral("接口异常") : QStringLiteral("已连接"));
    const bool changed = backendOnline_ != ok || backendState_ != state;

    latencyMs_ = healthOk ? int(timer.elapsed()) : 0;
    backendOnline_ = ok;
    backendState_ = state;

    if (!ok && !error.isEmpty())
        backendState_ = QStringLiteral("未连接");
    if (healthOk && !protoClient_.ready())
    {
        protoReconnectTimer_.stop();
        connectProtoTransport();
    }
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

void AppController::restoreWindowGeometry()
{
    if (!window_) return;
    const QJsonArray arr = settings_.value(QStringLiteral("window/geometry")).toArray();
    if (arr.size() != 4) return;
    QRect geo(arr[0].toInt(), arr[1].toInt(), arr[2].toInt(), arr[3].toInt());
    if (geo.width() < 640 || geo.height() < 480) return;
    bool visible = false;
    for (QScreen *screen : QGuiApplication::screens())
        if (screen->availableGeometry().intersects(geo)) { visible = true; break; }
    if (!visible)
    {
        if (QScreen *primary = QGuiApplication::primaryScreen())
        {
            const QRect avail = primary->availableGeometry();
            geo.moveCenter(avail.center());
        }
    }
    window_->setGeometry(geo);
}

void AppController::saveWindowGeometry()
{
    if (!window_ || window_->visibility() == QWindow::Maximized) return;
    const QRect geo = window_->geometry();
    QJsonArray arr{geo.x(), geo.y(), geo.width(), geo.height()};
    settings_.insert(QStringLiteral("window/geometry"), arr);
    saveSettings();
}

void AppController::closeWindow()
{
    saveWindowGeometry();
    if (window_)
        window_->close();
    else
        QCoreApplication::quit();
}

void AppController::startSystemMove()
{
    if (!window_)
        return;
    if (window_->startSystemMove())
        return;
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(window_->winId());
    if (hwnd)
    {
        ReleaseCapture();
        SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
    }
#endif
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
    supports[QStringLiteral("tray")] = trayAvailable_;
    supports[QStringLiteral("notifications")] = true;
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

void AppController::resolveBackendHost()
{
    const QString host = QUrl(backendBase_).host();
    backendHost_ = host;
    backendResolved_.clear();
    backendDnsError_.clear();
    emit backendDnsChanged();
    if (host.isEmpty())
        return;
    QHostInfo::lookupHost(host, this, [this, host](const QHostInfo &info) {
        if (host != QUrl(backendBase_).host())
            return;
        if (info.error() != QHostInfo::NoError || info.addresses().isEmpty())
        {
            backendDnsError_ = info.errorString();
            emit backendDnsChanged();
            return;
        }
        QStringList ips;
        for (const QHostAddress &address : info.addresses())
            ips.append(address.toString());
        backendResolved_ = ips.join(QStringLiteral(", "));
        emit backendDnsChanged();
    });
}

QString AppController::normalizedBase(const QString &value) const
{
    QString base = value.trimmed();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    if (!base.isEmpty() && !base.contains(QStringLiteral("://")))
        base.prepend(QStringLiteral("http://"));
    return base;
}
