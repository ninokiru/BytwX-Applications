// BytwX Settings (M5.1).
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/platformstate.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Settings"));
    BytwX::loadBundledFonts();

    BytwX::PlatformState platform;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Platform"), &platform);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.settings", "SettingsApp");
    return app.exec();
}
