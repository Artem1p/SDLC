#include <QCommandLineParser>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("FlowerBox"));
    QGuiApplication::setOrganizationName(QStringLiteral("FlowerBox"));

    // --tab N открывает нужную вкладку, --screenshot file.png сохраняет снимок окна и закрывает приложение
    // (для отчётов и проверки интерфейса без ручных кликов)
    QCommandLineParser parser;
    const QCommandLineOption tabOption(QStringLiteral("tab"), QStringLiteral("Вкладка 0–4"), QStringLiteral("index"));
    const QCommandLineOption shotOption(QStringLiteral("screenshot"), QStringLiteral("Снимок окна"), QStringLiteral("file"));
    // --demo заполняет конструктор примером букета (7 роз, 5 пионов, эвкалипт) и открывает шаг упаковки
    const QCommandLineOption demoOption(QStringLiteral("demo"), QStringLiteral("Пример букета в конструкторе"));
    parser.addOptions({ tabOption, shotOption, demoOption });
    parser.process(app);

    // Basic даёт полный контроль над внешним видом — стиль задан в Theme.qml
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("FlowerBox", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window && parser.isSet(demoOption))
        QMetaObject::invokeMethod(window, "fillDemo");
    if (window && parser.isSet(tabOption))
        window->setProperty("tab", parser.value(tabOption).toInt());
    if (window && parser.isSet(shotOption)) {
        const QString file = parser.value(shotOption);
        QTimer::singleShot(1500, window, [window, file] {
            window->grabWindow().save(file);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
