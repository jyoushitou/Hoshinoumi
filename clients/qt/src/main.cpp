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
#include <QLockFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QDir>
#include <QStandardPaths>
#include <QElapsedTimer>
#include <memory>
#include <QImage>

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
    if (QSystemTrayIcon::isSystemTrayAvailable())
    {
        QIcon trayIcon;
        QPixmap source(QStringLiteral(":/assets/hoshinoumi.png"));
        if (source.isNull()) source = QApplication::windowIcon().pixmap(32, 32);
        if (source.isNull())
        {
            QPixmap pixmap(32, 32);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setBrush(QColor("#2563eb"));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(1, 1, 30, 30);
            painter.setPen(Qt::white);
            QFont font = painter.font();
            font.setPixelSize(17);
            font.setBold(true);
            painter.setFont(font);
            painter.drawText(pixmap.rect(), Qt::AlignCenter, QStringLiteral("H"));
            painter.end();
            source = pixmap;
        }
        for (int size : {16, 24, 32, 48})
            trayIcon.addPixmap(source.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        Utils::Out::outMsg("[qt] tray icon null=" + std::to_string(trayIcon.isNull() ? 1 : 0));
        tray = new QSystemTrayIcon(trayIcon, &app);
        tray->setToolTip(QStringLiteral("Hoshinoumi · Qt"));
        QMenu *trayMenu = new QMenu();
        QAction *showAction = trayMenu->addAction(QStringLiteral("打开 Hoshinoumi"));
        QAction *hideAction = trayMenu->addAction(QStringLiteral("隐藏窗口"));
        trayMenu->addSeparator();
        QAction *quitAction = trayMenu->addAction(QStringLiteral("退出"));
        tray->setContextMenu(trayMenu);
        QObject::connect(showAction, &QAction::triggered, &app, [window]() {
            if (!window) return;
            window->show();
            window->raise();
            window->requestActivate();
        });
        QObject::connect(hideAction, &QAction::triggered, &app, [window]() {
            if (window) window->hide();
        });
        QObject::connect(quitAction, &QAction::triggered, &app, [tray, &app]() {
            if (tray) tray->hide();
            app.quit();
        });
        QObject::connect(tray, &QSystemTrayIcon::activated, &app, [window](QSystemTrayIcon::ActivationReason reason) {
            if (!window || (reason != QSystemTrayIcon::Trigger && reason != QSystemTrayIcon::DoubleClick)) return;
            window->setVisible(!window->isVisible());
            if (window->isVisible()) { window->raise(); window->requestActivate(); }
        });
        app.setQuitOnLastWindowClosed(false);
        tray->show();
        Utils::Out::outMsg("[qt] tray available=" + std::to_string(QSystemTrayIcon::isSystemTrayAvailable() ? 1 : 0)
                           + " visible=" + std::to_string(tray->isVisible() ? 1 : 0));
        QTimer::singleShot(1500, tray, [tray]() {
            tray->hide();
            tray->show();
            Utils::Out::outMsg("[qt] tray re-register visible=" + std::to_string(tray->isVisible() ? 1 : 0));
            Utils::Out::flush();
        });
    }
    else
    {
        Utils::Out::outMsg("[qt] system tray unavailable, continue without tray");
    }
    Utils::Out::flush();
    controller.setTrayAvailable(tray != nullptr);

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
