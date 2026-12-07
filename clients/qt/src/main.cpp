#include "app_controller.h"

#include <QApplication>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#ifdef Q_OS_UNIX
#include <QDBusConnection>
#include <QDBusMessage>
#endif
#include <QMenu>
#include <QAction>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include "Utils.h"
#include <QTimer>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif
#include <QLockFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QDir>
#include <QStandardPaths>
#include <QElapsedTimer>
#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#endif
#include <memory>
#include <QImage>


#ifdef Q_OS_WIN
namespace {
QQuickWindow *g_trayWindow = nullptr;
QApplication *g_trayApp = nullptr;
UINT g_trayMessage = WM_APP + 88;
HWND g_trayHwnd = nullptr;
HICON g_trayIcon = nullptr;
NOTIFYICONDATAW g_trayData{};

void trayToggleWindow()
{
    if (!g_trayWindow) return;
    g_trayWindow->setVisible(!g_trayWindow->isVisible());
    if (g_trayWindow->isVisible()) { g_trayWindow->raise(); g_trayWindow->requestActivate(); }
}

void trayAction(UINT action)
{
    if (action == WM_LBUTTONUP || action == WM_LBUTTONDBLCLK) { trayToggleWindow(); return; }
    if (action != WM_RBUTTONUP) return;
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, L"打开 Hoshinoumi");
    AppendMenuW(menu, MF_STRING, 2, L"隐藏窗口");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 3, L"退出");
    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(g_trayHwnd);
    const int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                  pt.x, pt.y, 0, g_trayHwnd, nullptr);
    DestroyMenu(menu);
    if (cmd == 1 && g_trayWindow) { g_trayWindow->show(); g_trayWindow->raise(); g_trayWindow->requestActivate(); }
    else if (cmd == 2 && g_trayWindow) g_trayWindow->hide();
    else if (cmd == 3 && g_trayApp) g_trayApp->quit();
}

class TrayEventFilter final : public QAbstractNativeEventFilter
{
public:
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override
    {
        MSG *msg = static_cast<MSG *>(message);
        if (msg && msg->message == g_trayMessage)
        {
            trayAction(LOWORD(msg->lParam));
            return true;
        }
        return false;
    }
};
TrayEventFilter *g_trayFilter = nullptr;

bool createNativeTray(QQuickWindow *window, QApplication *app)
{
    if (!window || !app) return false;
    g_trayWindow = window;
    g_trayApp = app;
    g_trayHwnd = reinterpret_cast<HWND>(window->winId());
    if (!g_trayHwnd) return false;

    if (!g_trayFilter)
    {
        g_trayFilter = new TrayEventFilter();
        app->installNativeEventFilter(g_trayFilter);
    }
    const std::wstring exe = QCoreApplication::applicationFilePath().toStdWString();
    ExtractIconExW(exe.c_str(), 0, nullptr, &g_trayIcon, 1);
    if (!g_trayIcon) g_trayIcon = LoadIconW(nullptr, IDI_APPLICATION);

    ZeroMemory(&g_trayData, sizeof(g_trayData));
    g_trayData.cbSize = sizeof(g_trayData);
    g_trayData.hWnd = g_trayHwnd;
    g_trayData.uID = 1;
    g_trayData.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_trayData.uCallbackMessage = g_trayMessage;
    g_trayData.hIcon = g_trayIcon;
    wcscpy_s(g_trayData.szTip, L"Hoshinoumi");
    const BOOL added = Shell_NotifyIconW(NIM_ADD, &g_trayData);
    if (!added)
        Utils::Out::outMsg("[qt] Shell_NotifyIcon failed error=" + std::to_string(GetLastError()));
    return added == TRUE;
}
}
#endif

int main(int argc, char *argv[])
{
    QElapsedTimer startupTimer;
    startupTimer.start();
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication app(argc, argv);
    QGuiApplication::setDesktopFileName(QStringLiteral("hoshinoumi-qt"));
#ifdef Q_OS_WIN
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Direct3D11);
    qputenv("QSG_RHI_BACKEND", "d3d11");
#endif
    QCoreApplication::setOrganizationName(QStringLiteral("Hoshinoumi"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("hoshinoumi.local"));
    QCoreApplication::setApplicationName(QStringLiteral("HoshinoumiQt"));
    QCoreApplication::setApplicationVersion(QStringLiteral("35.13.4.1"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/assets/hoshinoumi.png")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    AppController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("clientApp"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    controller.setWindow(window);

    const QStringList startupArgs = app.arguments();
    bool lowEffects = startupArgs.contains(QStringLiteral("--low-effects"))
        || qEnvironmentVariable("HOSHINOUMI_LOW_EFFECTS") == QStringLiteral("1");
    const QString rhi = qEnvironmentVariable("QSG_RHI_BACKEND").toLower();
    if (rhi.contains(QStringLiteral("software")) || qEnvironmentVariable("QT_QUICK_BACKEND") == QStringLiteral("software"))
        lowEffects = true;
    controller.setEffectsEnabled(!lowEffects);

    auto firstFrame = std::make_shared<bool>(false);
    QObject::connect(window, &QQuickWindow::frameSwapped, &app, [&controller, firstFrame, &startupTimer]() {
        if (*firstFrame) return;
        *firstFrame = true;
        const int ms = int(startupTimer.elapsed());
        controller.setFirstFrameMs(ms);
        Utils::Out::outMsg("[qt] first frame " + std::to_string(ms) + "ms");
        Utils::Out::flush();
    });

    // 单实例：第二个进程拉起已有窗口后直接退出
    const QString lockDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(lockDir);
    QLockFile singleLock(lockDir + QStringLiteral("/instance.lock"));
    singleLock.setStaleLockTime(30000);
    Utils::Out::outMsg("[qt] single-instance lock attempt");
    Utils::Out::flush();
    if (!singleLock.tryLock(100))
    {
        QLocalSocket socket;
        socket.connectToServer(QStringLiteral("hoshinoumi-qt-single"));
        if (socket.waitForConnected(500))
        {
            socket.write("show");
            socket.waitForBytesWritten(500);
        }
        return 0;
    }
    QLocalServer singleServer;
    QLocalServer::removeServer(QStringLiteral("hoshinoumi-qt-single"));
    if (singleServer.listen(QStringLiteral("hoshinoumi-qt-single")))
    {
        QObject::connect(&singleServer, &QLocalServer::newConnection, &app, [&singleServer, window]() {
            while (QLocalSocket *client = singleServer.nextPendingConnection())
            {
                client->deleteLater();
                if (!window) continue;
                window->show();
                window->raise();
                window->requestActivate();
            }
        });
    }
    if (window && window->rendererInterface())
    {
        Utils::Out::outMsg("[qt] rhi backend=" + std::to_string(static_cast<int>(window->rendererInterface()->graphicsApi())));
        Utils::Out::flush();
    }

    QSystemTrayIcon *tray = nullptr;
#ifdef Q_OS_WIN
    const bool nativeTray = createNativeTray(window, &app);
    controller.setTrayAvailable(nativeTray);
    if (nativeTray)
    {
        app.setQuitOnLastWindowClosed(false);
        Utils::Out::outMsg("[qt] native tray shown");
        QObject::connect(&app, &QCoreApplication::aboutToQuit, [&app]() {
            if (g_trayHwnd) Shell_NotifyIconW(NIM_DELETE, &g_trayData);
            if (g_trayFilter) { app.removeNativeEventFilter(g_trayFilter); delete g_trayFilter; g_trayFilter = nullptr; }
        });
    }
    else
    {
        Utils::Out::outMsg("[qt] native tray failed");
    }
#else
    if (QSystemTrayIcon::isSystemTrayAvailable())
    {
        tray = new QSystemTrayIcon(QApplication::windowIcon(), &app);
        tray->setToolTip(QStringLiteral("Hoshinoumi · Qt"));
        QMenu *trayMenu = new QMenu();
        QAction *showAction = trayMenu->addAction(QStringLiteral("打开 Hoshinoumi"));
        QAction *hideAction = trayMenu->addAction(QStringLiteral("隐藏窗口"));
        trayMenu->addSeparator();
        QAction *quitAction = trayMenu->addAction(QStringLiteral("退出"));
        tray->setContextMenu(trayMenu);
        QObject::connect(showAction, &QAction::triggered, &app, [window]() {
            if (!window) return;
            window->show(); window->raise(); window->requestActivate();
        });
        QObject::connect(hideAction, &QAction::triggered, &app, [window]() { if (window) window->hide(); });
        QObject::connect(quitAction, &QAction::triggered, &app, [tray, &app]() { if (tray) tray->hide(); app.quit(); });
        QObject::connect(tray, &QSystemTrayIcon::activated, &app, [window](QSystemTrayIcon::ActivationReason reason) {
            if (!window || (reason != QSystemTrayIcon::Trigger && reason != QSystemTrayIcon::DoubleClick)) return;
            window->setVisible(!window->isVisible());
            if (window->isVisible()) { window->raise(); window->requestActivate(); }
        });
        app.setQuitOnLastWindowClosed(false);
        tray->show();
        controller.setTrayAvailable(true);
        Utils::Out::outMsg("[qt] tray icon shown");
    }
    else
    {
        controller.setTrayAvailable(false);
        Utils::Out::outMsg("[qt] system tray unavailable");
    }
#endif
    Utils::Out::flush();

    QObject::connect(&controller, &AppController::notificationRequested, &app,
        [tray](const QString &title, const QString &body) {
#ifdef Q_OS_UNIX
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (bus.isConnected())
        {
            QDBusMessage msg = QDBusMessage::createMethodCall(
                QStringLiteral("org.freedesktop.Notifications"),
                QStringLiteral("/org/freedesktop/Notifications"),
                QStringLiteral("org.freedesktop.Notifications"),
                QStringLiteral("Notify"));
            msg << QStringLiteral("Hoshinoumi") << 0u << QStringLiteral("dialog-information")
                << title << body << QStringList() << QVariantMap() << 5000;
            bus.call(msg, QDBus::NoBlock);
            return;
        }
#endif
        if (tray)
            tray->showMessage(title, body, QSystemTrayIcon::Information, 5000);
    });

    const QStringList args = app.arguments();
    Utils::Out::outMsg("[qt] args=" + args.join(QLatin1Char(' ')).toStdString());
    Utils::Out::flush();
    if (args.contains(QStringLiteral("--autostart-on")))
        controller.setAutoStart(true);
    if (args.contains(QStringLiteral("--autostart-off")))
        controller.setAutoStart(false);
    if (args.contains(QStringLiteral("--compact-smoke")))
        QTimer::singleShot(700, &app, [&controller]() { controller.toggleCompactMode(); });
    if (args.contains(QStringLiteral("--preview-smoke")))
        QTimer::singleShot(900, &app, [&controller]() { controller.showDragPreview(QStringLiteral("status"), 1100, 500); });
    if (args.contains(QStringLiteral("--ghost-smoke")))
        QTimer::singleShot(900, &app, [window]() { if (window) window->setProperty("ghostSmoke", true); });
    if (args.contains(QStringLiteral("--status-float-smoke")))
        QTimer::singleShot(900, &app, [window]() { if (window) window->setProperty("statusFloatSmoke", true); });
    if (args.contains(QStringLiteral("--float-smoke")))
        QTimer::singleShot(900, &app, [window]() { if (window) window->setProperty("floatSmoke", true); });
    if (args.contains(QStringLiteral("--files-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "files");
            controller.loadFiles();
        });
    }
    if (args.contains(QStringLiteral("--settings-smoke")))
    {
        QTimer::singleShot(700, &app, [window]() { if (window) window->setProperty("activePage", "settings"); });
    }
    if (args.contains(QStringLiteral("--logs-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "logs");
            controller.loadLogs(100);
        });
    }
    if (args.contains(QStringLiteral("--tasks-smoke")))
    {
        QTimer::singleShot(2600, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "tasks");
            controller.loadTasks();
        });
    }
    if (args.contains(QStringLiteral("--commands-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "commands");
            controller.loadCommands();
        });
    }
    if (args.contains(QStringLiteral("--persona-new-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) { window->setProperty("activePage", "persona"); window->setProperty("personaNewSmoke", true); }
            controller.loadPersonas();
        });
    }
    if (args.contains(QStringLiteral("--persona-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "persona");
            controller.loadPersonas();
        });
    }
    if (args.contains(QStringLiteral("--info-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "info");
            controller.loadInfo();
        });
    }
    if (args.contains(QStringLiteral("--weekly-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "weekly");
            controller.loadWeeklyPlan();
        });
    }
    if (args.contains(QStringLiteral("--savings-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "savings");
            controller.loadSavings();
        });
    }
    if (args.contains(QStringLiteral("--relation-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "relation");
            controller.loadRelation();
        });
    }
    if (args.contains(QStringLiteral("--memory-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "memory");
            controller.loadMemories();
        });
    }
    if (args.contains(QStringLiteral("--dual-smoke")))
        QTimer::singleShot(700, &app, [window]() { if (window) window->setProperty("dualPane", true); });
    if (args.contains(QStringLiteral("--pin-smoke")))
        QTimer::singleShot(700, &app, [&controller]() { controller.toggleAlwaysOnTop(); });
    if (args.contains(QStringLiteral("--files-smoke")))
    {
        QTimer::singleShot(700, &app, [window, &controller]() {
            if (window) window->setProperty("activePage", "files");
            controller.loadFiles();
        });
    }
    if (args.contains(QStringLiteral("--settings-smoke")))
    {
        QTimer::singleShot(900, &app, [window]() {
            if (window)
                window->setProperty("settingsOpen", true);
        });
    }
    const int loginAt = args.indexOf(QStringLiteral("--login-smoke"));
    if (loginAt >= 0 && loginAt + 2 < args.size())
        controller.login(args.at(loginAt + 1), args.at(loginAt + 2));

    const int sendAt = args.indexOf(QStringLiteral("--send-smoke"));
    if (sendAt >= 0 && sendAt + 1 < args.size())
    {
        const QString text = args.at(sendAt + 1);
        QTimer::singleShot(1600, &app, [&controller, text]() { controller.sendText(text); });
    }

    const int shotAt = args.indexOf(QStringLiteral("--screenshot"));
    if (shotAt >= 0 && shotAt + 1 < args.size())
    {
        const QString path = args.at(shotAt + 1);
        int delayMs = args.contains(QStringLiteral("--send-smoke")) ? 5000 : 2500;
        const int delayAt = args.indexOf(QStringLiteral("--screenshot-delay"));
        if (delayAt >= 0 && delayAt + 1 < args.size())
            delayMs = args.at(delayAt + 1).toInt();
        QTimer::singleShot(delayMs, &app, [window, path, &app]() {
            if (window)
                window->grabWindow().save(path);
            app.quit();
        });
    }
    else if (args.contains(QStringLiteral("--smoke")))
    {
        QTimer::singleShot(1200, &app, &QCoreApplication::quit);
    }
    return app.exec();
}
