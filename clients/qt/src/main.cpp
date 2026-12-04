#include "app_controller.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include "Utils.h"
#include <QTimer>
#include <QImage>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Direct3D11);
    qputenv("QSG_RHI_BACKEND", "d3d11");
#endif
    QCoreApplication::setOrganizationName(QStringLiteral("Hoshinoumi"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("hoshinoumi.local"));
    QCoreApplication::setApplicationName(QStringLiteral("HoshinoumiQt"));
    QCoreApplication::setApplicationVersion(QStringLiteral("35.12.2.4"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qml/assets/hoshinoumi.png")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    AppController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("clientApp"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    controller.setWindow(window);
    if (window && window->rendererInterface())
    {
        Utils::Out::outMsg("[qt] rhi backend=" + std::to_string(static_cast<int>(window->rendererInterface()->graphicsApi())));
        Utils::Out::flush();
    }

    const QStringList args = app.arguments();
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
