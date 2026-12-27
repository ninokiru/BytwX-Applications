// BytwX Terminal (M5.3) — tabs shell terminal over $SHELL.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/shellprocess.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Terminal"));
    BytwX::loadBundledFonts();

    BytwX::ShellProcess shell;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Shell"), &shell);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.Terminal", "Terminal");
    return app.exec();
}
