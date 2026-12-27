// BytwX Archive Manager (M5.7).
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/archives.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("ArchiveManager"));
    BytwX::loadBundledFonts();

    BytwX::Archives archives;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Archives"), &archives);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.archivemanager", "Archives");
    return app.exec();
}
