// BytwX Text Editor (M5.8) — tabs, find, autosave drafts.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("TextEditor"));
    BytwX::loadBundledFonts();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.TextEditor", "Editor");
    return app.exec();
}
