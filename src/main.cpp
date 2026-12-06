#include <QCommandLineParser>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTimer>

#include <algorithm>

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
    // --page name открывает экран поверх вкладок: product, reviews, tracking, notifications, favorites,
    // occasion, addresses, payments, settings, support, edit, intro, login
    const QCommandLineOption pageOption(QStringLiteral("page"), QStringLiteral("Экран поверх вкладок"), QStringLiteral("name"));
    // --wait мс: сколько ждать перед снимком (чтобы успел загрузиться каталог с сервера)
    const QCommandLineOption waitOption(QStringLiteral("wait"), QStringLiteral("Пауза перед снимком, мс"), QStringLiteral("ms"), QStringLiteral("1500"));
    // --splash 0.6: остановить заставку на этом кадре (0…1) — для снимка
    const QCommandLineOption splashOption(QStringLiteral("splash"), QStringLiteral("Кадр заставки 0–1"), QStringLiteral("t"));
    parser.addOptions({ tabOption, shotOption, demoOption, pageOption, waitOption, splashOption });
    parser.process(app);

    // Снимки экрана не трогают данные пользователя: отдельное чистое хранилище
    if (parser.isSet(shotOption)) {
        QGuiApplication::setOrganizationName(QStringLiteral("FlowerBoxScreenshots"));
        QSettings().clear();
    }

    // Basic даёт полный контроль над внешним видом — стиль задан в Theme.qml
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("FlowerBox", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    // для показа и снимков сразу открываем приложение, без приветствия и входа
    if (window && (parser.isSet(tabOption) || parser.isSet(demoOption) || parser.isSet(pageOption)))
        QMetaObject::invokeMethod(window, "skipIntro");
    if (window && parser.isSet(splashOption))
        window->setProperty("splashFrame", parser.value(splashOption).toDouble());
    if (window && parser.isSet(tabOption))
        window->setProperty("tab", parser.value(tabOption).toInt());
    // пример букета и экран букета зависят от каталога с сервера: с ключом --wait открываем их,
    // когда каталог уже успел загрузиться (за 2,5 с до снимка)
    const bool demo = parser.isSet(demoOption);
    const QString page = parser.value(pageOption);
    const int later = parser.isSet(waitOption) ? std::max(0, parser.value(waitOption).toInt() - 2500) : 0;
    if (window)
        QTimer::singleShot(later, window, [window, demo, page] {
            if (demo)
                QMetaObject::invokeMethod(window, "fillDemo");
            if (!page.isEmpty())
                QMetaObject::invokeMethod(window, "openPage", Q_ARG(QVariant, page), Q_ARG(QVariant, QVariantMap()));
        });
    if (window && parser.isSet(shotOption)) {
        const QString file = parser.value(shotOption);
        QTimer::singleShot(parser.value(waitOption).toInt(), window, [window, file] {
            window->grabWindow().save(file);
            // exit, а не quit: quit спрашивает окно, а оно не закрывается, пока открыт экран поверх вкладок
            QCoreApplication::exit(0);
        });
    }

    return app.exec();
}
