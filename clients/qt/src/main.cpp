#include "app_controller.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Hoshinoumi"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("hoshinoumi.local"));
    QCoreApplication::setApplicationName(QStringLiteral("HoshinoumiQt"));
    QCoreApplication::setApplicationVersion(QStringLiteral("35.11.0.1"));

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    AppController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("clientApp"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    controller.setWindow(window);
    return app.exec();
}
