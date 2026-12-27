// BytwX Screenshot (M5.5) — fullscreen grab via QScreen::grabWindow.
// Wayland region/window capture via portals is the planned upgrade (M1.4 §5);
// X11 path works today. Status: Experimental.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Screenshot"));
    BytwX::loadBundledFonts();

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.screenshot", "Screenshot");
    return app.exec();
}
