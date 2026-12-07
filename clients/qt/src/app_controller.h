#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QVariantList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QRect>
#include "net/proto_client.h"
#include "net/transport_router.h"
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;
class QWindow;
class QAudioSource;
class QBuffer;
class QQmlEngine;
class QWidget;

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
    Q_PROPERTY(QString transportMode READ transportMode NOTIFY transportModeChanged)
    Q_PROPERTY(QString displayServer READ displayServer CONSTANT)
    Q_PROPERTY(QVariantMap screenInfo READ screenInfo NOTIFY screenInfoChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY trayAvailableChanged)
    Q_PROPERTY(int firstFrameMs READ firstFrameMs NOTIFY startupChanged)
    Q_PROPERTY(bool effectsEnabled READ effectsEnabled NOTIFY startupChanged)
    Q_PROPERTY(QString transportEndpoint READ transportEndpoint NOTIFY transportModeChanged)
    Q_PROPERTY(int protoPort READ protoPort WRITE setProtoPort NOTIFY protoPortChanged)
    Q_PROPERTY(QVariantMap featureTransports READ featureTransports NOTIFY featureTransportChanged)
    Q_PROPERTY(bool autoStart READ autoStart NOTIFY autoStartChanged)
    Q_PROPERTY(bool alwaysOnTop READ alwaysOnTop NOTIFY alwaysOnTopChanged)
    Q_PROPERTY(bool compactMode READ compactMode NOTIFY compactModeChanged)
    Q_PROPERTY(QVariantList memoryItems READ memoryItems NOTIFY memoryChanged)
    Q_PROPERTY(QVariantMap memoryProfile READ memoryProfile NOTIFY memoryChanged)
    Q_PROPERTY(QVariantMap memoryStats READ memoryStats NOTIFY memoryChanged)
    Q_PROPERTY(bool memoryLoading READ memoryLoading NOTIFY memoryChanged)
    Q_PROPERTY(QString memoryError READ memoryError NOTIFY memoryChanged)
    Q_PROPERTY(QVariantMap relationData READ relationData NOTIFY relationChanged)
    Q_PROPERTY(QVariantList relationEvents READ relationEvents NOTIFY relationChanged)
    Q_PROPERTY(bool relationLoading READ relationLoading NOTIFY relationChanged)
    Q_PROPERTY(QString relationError READ relationError NOTIFY relationChanged)
    Q_PROPERTY(QVariantMap savingsOverview READ savingsOverview NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsGoals READ savingsGoals NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsMonthly READ savingsMonthly NOTIFY savingsChanged)
    Q_PROPERTY(bool savingsLoading READ savingsLoading NOTIFY savingsChanged)
    Q_PROPERTY(QString savingsError READ savingsError NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsAccounts READ savingsAccounts NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsFixed READ savingsFixed NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsFunds READ savingsFunds NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList savingsFrozen READ savingsFrozen NOTIFY savingsChanged)
    Q_PROPERTY(QVariantList weeklyWeeks READ weeklyWeeks NOTIFY weeklyChanged)
    Q_PROPERTY(QVariantList weeklyCourses READ weeklyCourses NOTIFY weeklyChanged)
    Q_PROPERTY(int weeklyWeek READ weeklyWeek NOTIFY weeklyChanged)
    Q_PROPERTY(bool weeklyLoading READ weeklyLoading NOTIFY weeklyChanged)
    Q_PROPERTY(QString weeklyError READ weeklyError NOTIFY weeklyChanged)
    Q_PROPERTY(QVariantMap infoData READ infoData NOTIFY infoChanged)
    Q_PROPERTY(bool infoLoading READ infoLoading NOTIFY infoChanged)
    Q_PROPERTY(QString infoError READ infoError NOTIFY infoChanged)
    Q_PROPERTY(QVariantList personas READ personas NOTIFY personaChanged)
    Q_PROPERTY(QVariantMap personaDetail READ personaDetail NOTIFY personaChanged)
    Q_PROPERTY(QString activePersona READ activePersona NOTIFY personaChanged)
    Q_PROPERTY(bool personaLoading READ personaLoading NOTIFY personaChanged)
    Q_PROPERTY(QString personaError READ personaError NOTIFY personaChanged)
    Q_PROPERTY(QVariantList commandCatalog READ commandCatalog NOTIFY commandChanged)
    Q_PROPERTY(QVariantList tasks READ tasks NOTIFY tasksChanged)
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged)
    Q_PROPERTY(bool filesLoading READ filesLoading NOTIFY filesChanged)
    Q_PROPERTY(QString filesError READ filesError NOTIFY filesChanged)
    Q_PROPERTY(qint64 filesUsed READ filesUsed NOTIFY filesChanged)
    Q_PROPERTY(qint64 filesQuota READ filesQuota NOTIFY filesChanged)
    Q_PROPERTY(QVariantList logs READ logs NOTIFY logsChanged)
    Q_PROPERTY(bool logsLoading READ logsLoading NOTIFY logsChanged)
    Q_PROPERTY(QString logsError READ logsError NOTIFY logsChanged)
    Q_PROPERTY(bool tasksLoading READ tasksLoading NOTIFY tasksChanged)
    Q_PROPERTY(QString tasksError READ tasksError NOTIFY tasksChanged)
    Q_PROPERTY(QString commandResult READ commandResult NOTIFY commandChanged)
    Q_PROPERTY(bool commandLoading READ commandLoading NOTIFY commandChanged)
    Q_PROPERTY(QString commandError READ commandError NOTIFY commandChanged)
    Q_PROPERTY(QString backendHost READ backendHost NOTIFY backendDnsChanged)
    Q_PROPERTY(QString backendResolved READ backendResolved NOTIFY backendDnsChanged)
    Q_PROPERTY(QString backendDnsError READ backendDnsError NOTIFY backendDnsChanged)
    Q_PROPERTY(bool backendOnline READ backendOnline NOTIFY backendStateChanged)
    Q_PROPERTY(int latencyMs READ latencyMs NOTIFY backendStateChanged)
    Q_PROPERTY(QString capabilitiesJson READ capabilitiesJson NOTIFY capabilitiesChanged)
    Q_PROPERTY(QString userQq READ userQq NOTIFY authChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY authChanged)
    Q_PROPERTY(bool authBusy READ authBusy NOTIFY authChanged)
    Q_PROPERTY(QString authError READ authError NOTIFY authChanged)
    Q_PROPERTY(QString settingsPath READ settingsPath CONSTANT)
    Q_PROPERTY(bool needsSetup READ needsSetup NOTIFY authChanged)
    Q_PROPERTY(QString realtimeState READ realtimeState NOTIFY realtimeChanged)
    Q_PROPERTY(QString lastPush READ lastPush NOTIFY realtimeChanged)
    Q_PROPERTY(QString secretBackend READ secretBackend CONSTANT)
    Q_PROPERTY(QVariantList conversations READ conversations NOTIFY conversationsChanged)
    Q_PROPERTY(int unreadTotal READ unreadTotal NOTIFY conversationsChanged)
    Q_PROPERTY(QString activeTarget READ activeTarget NOTIFY activeConversationChanged)
    Q_PROPERTY(QString activeConversationName READ activeConversationName NOTIFY activeConversationChanged)
    Q_PROPERTY(QString activeConversationType READ activeConversationType NOTIFY activeConversationChanged)
    Q_PROPERTY(int activeMemberCount READ activeMemberCount NOTIFY activeConversationChanged)
    Q_PROPERTY(bool conversationsLoading READ conversationsLoading NOTIFY conversationsChanged)
    Q_PROPERTY(QString conversationsError READ conversationsError NOTIFY conversationsChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(bool messagesLoading READ messagesLoading NOTIFY messagesChanged)
    Q_PROPERTY(QString historyError READ historyError NOTIFY messagesChanged)
    Q_PROPERTY(bool hasMoreHistory READ hasMoreHistory NOTIFY messagesChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY sendStateChanged)
    Q_PROPERTY(QString sendError READ sendError NOTIFY sendStateChanged)
    Q_PROPERTY(QString recallError READ recallError NOTIFY messagesChanged)
    Q_PROPERTY(QString mediaError READ mediaError NOTIFY sendStateChanged)
    Q_PROPERTY(QString mediaNotice READ mediaNotice NOTIFY mediaNoticeChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(QVariantList groupMembers READ groupMembers NOTIFY groupMembersChanged)
    Q_PROPERTY(QVariantList stickers READ stickers NOTIFY stickersChanged)
    Q_PROPERTY(bool groupMembersLoading READ groupMembersLoading NOTIFY groupMembersChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    Q_PROPERTY(QString recordError READ recordError NOTIFY recordingChanged)

public:
    explicit AppController(QObject *parent = nullptr);

    QString appVersion() const;
    QString deviceId() const;
    QString deviceName() const;
    QString platform() const;
    QString qtVersion() const;
    QString backendBase() const;
    QString backendState() const;
    QString transportMode() const;
    QString displayServer() const;
    QVariantMap screenInfo() const;
    bool trayAvailable() const;
    void setTrayAvailable(bool available);
    int firstFrameMs() const;
    void setFirstFrameMs(int ms);
    bool effectsEnabled() const;
    void setEffectsEnabled(bool enabled);
    QString transportEndpoint() const;
    int protoPort() const;
    QVariantMap featureTransports() const;
    Q_INVOKABLE QVariantMap featureTransportInfo(const QString &feature) const;
    void setProtoPort(int port);
    bool autoStart() const;
    Q_INVOKABLE void setAutoStart(bool enabled);
    bool alwaysOnTop() const;
    bool compactMode() const;
    Q_INVOKABLE void toggleAlwaysOnTop();
    Q_INVOKABLE void toggleCompactMode();
    Q_INVOKABLE void loadMemories();
    Q_INVOKABLE void setMemoryLongterm(int id, bool longterm);
    Q_INVOKABLE void deleteMemory(int id);
    Q_INVOKABLE void loadRelation();
    Q_INVOKABLE void loadSavings();
    Q_INVOKABLE void addSavingsEntry(const QString &kind, const QString &account, const QString &amount, const QString &category, const QString &note);
    QVariantMap savingsOverview() const;
    QVariantList savingsGoals() const;
    QVariantList savingsMonthly() const;
    bool savingsLoading() const;
    QString savingsError() const;
    QVariantList savingsAccounts() const;
    QVariantList savingsFixed() const;
    QVariantList savingsFunds() const;
    QVariantList savingsFrozen() const;
    Q_INVOKABLE void loadWeeklyPlan(int week = 0);
    QVariantList weeklyWeeks() const;
    QVariantList weeklyCourses() const;
    int weeklyWeek() const;
    bool weeklyLoading() const;
    QString weeklyError() const;
    Q_INVOKABLE void loadInfo();
    QVariantMap infoData() const;
    bool infoLoading() const;
    QString infoError() const;
    Q_INVOKABLE void loadPersonas();
    Q_INVOKABLE void selectPersona(const QString &name);
    Q_INVOKABLE void activatePersona(const QString &name);
    Q_INVOKABLE void importPersonaFile(const QUrl &url);
    Q_INVOKABLE void createPersona(const QString &name, const QString &display, const QString &prompt, const QString &supplement, const QString &life);
    Q_INVOKABLE void exportPersonaFile(const QString &name, const QUrl &url);
    QVariantList personas() const;
    QVariantMap personaDetail() const;
    QString activePersona() const;
    bool personaLoading() const;
    QString personaError() const;
    Q_INVOKABLE QPoint cursorPos() const;
    Q_INVOKABLE void showDragPreview(const QString &kind, int x, int y);
    Q_INVOKABLE void moveDragPreview(int x, int y);
    Q_INVOKABLE void hideDragPreview();
    Q_INVOKABLE void roundFloatingWindow(QObject *window, int radius);
    Q_INVOKABLE void loadCommands();
    Q_INVOKABLE void loadTasks();
    Q_INVOKABLE void loadLogs(int limit = 100);
    Q_INVOKABLE void loadFiles();
    Q_INVOKABLE void uploadFile(const QUrl &url);
    Q_INVOKABLE void downloadFile(int id, const QUrl &url);
    Q_INVOKABLE void deleteFile(int id);
    Q_INVOKABLE void shareFile(int id);
    QVariantList files() const;
    bool filesLoading() const;
    QString filesError() const;
    qint64 filesUsed() const;
    qint64 filesQuota() const;
    QVariantList logs() const;
    bool logsLoading() const;
    QString logsError() const;
    Q_INVOKABLE void createTask(const QString &type, const QString &content, const QString &atTime, const QString &weekdays = QString());
    Q_INVOKABLE void toggleTask(int id, bool enabled);
    Q_INVOKABLE void runTask(int id);
    Q_INVOKABLE void deleteTask(int id);
    QVariantList tasks() const;
    bool tasksLoading() const;
    QString tasksError() const;
    Q_INVOKABLE void runCommand(const QString &command, const QString &argsText = QString());
    QVariantList commandCatalog() const;
    QString commandResult() const;
    bool commandLoading() const;
    QString commandError() const;
    QVariantMap relationData() const;
    QVariantList relationEvents() const;
    bool relationLoading() const;
    QString relationError() const;
    QVariantList memoryItems() const;
    QVariantMap memoryProfile() const;
    QVariantMap memoryStats() const;
    bool memoryLoading() const;
    QString memoryError() const;
    QString backendHost() const;
    QString backendResolved() const;
    QString backendDnsError() const;
    bool backendOnline() const;
    int latencyMs() const;
    QString capabilitiesJson() const;
    QString userQq() const;
    bool loggedIn() const;
    bool authBusy() const;
    QString authError() const;
    QString settingsPath() const;
    bool needsSetup() const;
    QString realtimeState() const;
    QString lastPush() const;
    QString secretBackend() const;
    QVariantList conversations() const;
    int unreadTotal() const;
    QString activeTarget() const;
    QString activeConversationName() const;
    QString activeConversationType() const;
    int activeMemberCount() const;
    bool conversationsLoading() const;
    QString conversationsError() const;
    QVariantList messages() const;
    bool messagesLoading() const;
    QString historyError() const;
    bool hasMoreHistory() const;
    bool sending() const;
    QString sendError() const;
    QString recallError() const;
    QString mediaError() const;
    QString mediaNotice() const;
    QVariantList searchResults() const;
    QVariantList groupMembers() const;
    QVariantList stickers() const;
    bool groupMembersLoading() const;
    bool recording() const;
    QString recordError() const;

    void setBackendBase(const QString &value);
    void setWindow(QWindow *window);

public slots:
    Q_INVOKABLE void refreshBackend();
    Q_INVOKABLE void login(const QString &user, const QString &password, const QString &setupCode = QString());
    Q_INVOKABLE void logout();
    Q_INVOKABLE void startRealtime();
    Q_INVOKABLE void stopRealtime();
    Q_INVOKABLE void clearPush();
    Q_INVOKABLE void refreshConversations();
    Q_INVOKABLE void selectConversation(const QString &target);
    Q_INVOKABLE void loadOlderHistory();
    Q_INVOKABLE void sendText(const QString &text);
    Q_INVOKABLE void recallMessage(const QString &messageId);
    Q_INVOKABLE void sendImageFile(const QUrl &fileUrl);
    Q_INVOKABLE void sendAudioFile(const QUrl &fileUrl);
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void downloadMedia(const QString &dataUrl, const QString &kind);
    Q_INVOKABLE void openMedia(const QString &dataUrl, const QString &kind);
    Q_INVOKABLE void shareMedia(const QString &dataUrl, const QString &kind);
    Q_INVOKABLE void searchMessages(const QString &query);
    Q_INVOKABLE void clearSearch();
    Q_INVOKABLE void loadGroupMembers();
    Q_INVOKABLE void retryFailed(const QString &messageId);
    Q_INVOKABLE void loadStickers();
    Q_INVOKABLE void redownloadStickers();
    Q_INVOKABLE void sendSticker(const QString &dataUrl);
    Q_INVOKABLE void reportCapabilities();
    Q_INVOKABLE void minimizeWindow();
    Q_INVOKABLE void toggleMaximize();
    Q_INVOKABLE void closeWindow();
    Q_INVOKABLE void startSystemMove();
    Q_INVOKABLE void startSystemResize(const QString &edge);

signals:
    void backendBaseChanged();
    void backendStateChanged();
    void transportModeChanged();
    void protoPortChanged();
    void featureTransportChanged();
    void screenInfoChanged();
    void trayAvailableChanged();
    void startupChanged();
    void notificationRequested(const QString &title, const QString &body);
    void autoStartChanged();
    void alwaysOnTopChanged();
    void compactModeChanged();
    void memoryChanged();
    void relationChanged();
    void savingsChanged();
    void weeklyChanged();
    void infoChanged();
    void personaChanged();
    void commandChanged();
    void tasksChanged();
    void logsChanged();
    void filesChanged();
    void dragPreviewFinished(const QString &kind, int x, int y);
    void backendDnsChanged();
    void capabilitiesChanged();
    void authChanged();
    void realtimeChanged();
    void conversationsChanged();
    void activeConversationChanged();
    void messagesChanged();
    void sendStateChanged();
    void mediaNoticeChanged();
    void searchResultsChanged();
    void groupMembersChanged();
    void recordingChanged();
    void stickersChanged();

private:
    QQmlEngine *qmlEngine_ = nullptr;
    QWidget *dragPreview_ = nullptr;
    QTimer *dragPreviewTimer_ = nullptr;
    QString dragPreviewKind_;
    QString stickerCacheDir() const;
    QString stickerCachePath(const QUrl &url) const;
    void cleanupStickerCache();
    void finishHealth(QElapsedTimer timer, int httpStatus, const QString &error);
    void restoreSession();
    void finishLogin(QNetworkReply *reply);
    void finishRestore(QNetworkReply *reply);
    void refreshSession();
    void finishRefresh(QNetworkReply *reply);
    void setAuthState(bool loggedIn, const QString &error = QString());
    QString authHeader() const;
    QJsonObject profile() const;
    static QString resolveSettingsFile();
    void loadHistory(const QString &target, bool older = false);
    void markConversationRead(const QString &target, int lastReadId);
    void finishProtoLogin(const QString &requestId, int status, const QString &error, const QString &dataJson);
    void startHttpLoginFallback();
    void resolveBackendHost();
    void connectProtoTransport();
    void scheduleProtoReconnect();
    QString httpBase() const;
    void recoverStream();
    void sendAttachment(const QString &kind, const QString &dataUrl, const QString &localUrl);
    QString readDataUrl(const QUrl &fileUrl, const QString &kind);
    QString saveMediaFile(const QString &dataUrl, const QString &kind);
    void loadSettings();
    void saveSettings();
    void registerEndpoint();
    void finishRegister(QNetworkReply *reply);
    void openEventStream();
    void readEventStream();
    void fetchDelivery();
    void finishDelivery(QNetworkReply *reply);
    void scheduleRealtimeRetry();
    QString eventBase() const;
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
    int protoPort_ = 27008;
    QHash<QString, QVariantMap> featureTransport_;
    bool alwaysOnTop_ = false;
    bool compactMode_ = false;
    QRect compactRestoreGeometry_;
    QVariantList memoryItems_;
    QVariantMap memoryProfile_;
    QVariantMap memoryStats_;
    bool memoryLoading_ = false;
    QString memoryError_;
    QVariantMap relationData_;
    QVariantList relationEvents_;
    bool relationLoading_ = false;
    QString relationError_;
    QVariantMap savingsOverview_;
    QVariantList savingsGoals_;
    QVariantList savingsMonthly_;
    bool savingsLoading_ = false;
    QString savingsError_;
    QVariantList savingsAccounts_;
    QVariantList savingsFixed_;
    QVariantList savingsFunds_;
    QVariantList savingsFrozen_;
    QVariantList weeklyWeeks_;
    QVariantList weeklyCourses_;
    int weeklyWeek_ = 1;
    bool weeklyLoading_ = false;
    QString weeklyError_;
    QVariantMap infoData_;
    bool infoLoading_ = false;
    QString infoError_;
    QVariantList personas_;
    QVariantMap personaDetail_;
    QString activePersona_;
    bool personaLoading_ = false;
    QString personaError_;
    QVariantList commandCatalog_;
    QVariantList files_;
    bool filesLoading_ = false;
    QString filesError_;
    qint64 filesUsed_ = 0;
    qint64 filesQuota_ = 0;
    QVariantList logs_;
    bool logsLoading_ = false;
    QString logsError_;
    QVariantList tasks_;
    bool tasksLoading_ = false;
    QString tasksError_;
    QString commandResult_;
    bool commandLoading_ = false;
    QString commandError_;
    QString accessToken_;
    QString refreshToken_;
    QString userQq_;
    QString pendingUser_;
    QString authError_;
    bool loggedIn_ = false;
    bool authBusy_ = false;
    bool restored_ = false;
    bool needsSetup_ = false;
    QString backendState_ = QStringLiteral("连接中");
    bool backendOnline_ = false;
    QString transportMode_ = QStringLiteral("HTTP");
    QString backendHost_;
    QString backendResolved_;
    QString backendDnsError_;
    int latencyMs_ = 0;
    QNetworkReply *streamReply_ = nullptr;
    QByteArray streamBuffer_;
    QTimer streamRetry_;
    QTimer streamPollTimer_;
    int streamPollAttempts_ = 0;
    QString endpointToken_;
    int endpointId_ = 0;
    int afterId_ = 0;
    bool deliveryBusy_ = false;
    QString realtimeState_ = QStringLiteral("未连接");
    QString lastPush_;
    QVariantList conversations_;
    QString activeTarget_;
    QString activeConversationName_;
    QString activeConversationType_;
    int activeMemberCount_ = 0;
    bool conversationsLoading_ = false;
    QString conversationsError_;
    QVariantList messages_;
    bool messagesLoading_ = false;
    QString historyError_;
    bool hasMoreHistory_ = false;
    int oldestMessageId_ = 0;
    int lastSeq_ = 0;
    bool sending_ = false;
    QString sendError_;
    QString streamJob_;
    QString streamUserLocalId_;
    QString recallError_;
    QString mediaError_;
    QString mediaNotice_;
    QTimer mediaNoticeTimer_;
    QVariantList searchResults_;
    QVariantList groupMembers_;
    bool groupMembersLoading_ = false;
    QVariantList stickers_;
    QAudioSource *audioSource_ = nullptr;
    QBuffer *audioBuffer_ = nullptr;
    QTimer recordTimer_;
    bool recording_ = false;
    QString recordError_;
    ProtoClient protoClient_;
    QVariantMap screenInfo_;
    bool trayAvailable_ = false;
    int firstFrameMs_ = 0;
    bool effectsEnabled_ = true;
    void updateScreenInfo();
    void restoreWindowGeometry();
    void saveWindowGeometry();
    std::unique_ptr<TransportRouter> transport_;
    QTimer protoReconnectTimer_;
    int protoReconnectAttempt_ = 0;
    QString protoLoginUser_;
    QString protoLoginPassword_;
    QString protoSetupCode_;
    bool protoLoginPending_ = false;
    bool httpFallbackStarted_ = false;
    QString protoLoginRequestId_;
};
