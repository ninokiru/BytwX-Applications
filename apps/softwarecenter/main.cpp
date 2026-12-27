// BytwX Software Center (M5.6) — PackageKit client.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/packagekit.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("SoftwareCenter"));
    BytwX::loadBundledFonts();

    BytwX::PackageKit packages;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Packages"), &packages);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.softwarecenter", "SoftwareCenter");
    return app.exec();
}
