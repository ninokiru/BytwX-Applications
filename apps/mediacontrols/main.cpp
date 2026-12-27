// BytwX Media Controls (M5.10) — MPRIS client.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/mpris.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("MediaControls"));
    BytwX::loadBundledFonts();

    BytwX::MprisClient mpris;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Mpris"), &mpris);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.mediacontrols", "MediaControls");
    return app.exec();
}
