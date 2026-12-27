// BytwX System Monitor (M5.4).
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/processmodel.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("SystemMonitor"));
    BytwX::loadBundledFonts();

    BytwX::ProcessModel processes;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Processes"), &processes);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.systemmonitor", "Monitor");
    return app.exec();
}
