// BytwX Calculator (M5.9) — standard mode with expression history.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "src/evaluator.h"
#include <bxfonts.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Calculator"));
    BytwX::loadBundledFonts();

    BytwX::Evaluator evaluator;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Calculator"), &evaluator);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.Calculator", "Calculator");
    return app.exec();
}
