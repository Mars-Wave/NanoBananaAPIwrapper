#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "geminihandler.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);


    QQuickStyle::setStyle("Material");

    QQmlApplicationEngine engine;

    GeminiHandler geminiHandler;
    engine.rootContext()->setContextProperty("geminiHandler", &geminiHandler);

    QObject::connect(&app, &QGuiApplication::aboutToQuit, &geminiHandler, &GeminiHandler::saveSettings);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("NanoBananaImageGen", "Main");

    return app.exec();
}
