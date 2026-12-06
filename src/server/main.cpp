#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <QUrl>

#include "server/FlowerImage.h"
#include "server/ShopServer.h"

// FlowerBox Сервер: API для приложения и панель флориста в одном окне
int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("FlowerBox"));
    QGuiApplication::setApplicationName(QStringLiteral("FlowerBoxServer"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // --tab N открывает вкладку панели, --form flower|product — форму добавления,
    // --screenshot file.png сохраняет снимок окна (для отчёта)
    QCommandLineParser parser;
    const QCommandLineOption tabOption(QStringLiteral("tab"), QStringLiteral("Вкладка 0–6"), QStringLiteral("index"));
    const QCommandLineOption formOption(QStringLiteral("form"), QStringLiteral("Форма flower или product"), QStringLiteral("name"));
    const QCommandLineOption shotOption(QStringLiteral("screenshot"), QStringLiteral("Снимок окна"), QStringLiteral("file"));
    // --cut фото.jpg --out цветок.png: вырезать цветок из фото без запуска сервера (проверка качества вырезания)
    const QCommandLineOption cutOption(QStringLiteral("cut"), QStringLiteral("Вырезать цветок из фото"), QStringLiteral("photo"));
    const QCommandLineOption outOption(QStringLiteral("out"), QStringLiteral("Куда сохранить"), QStringLiteral("file"));
    const QCommandLineOption tolOption(QStringLiteral("tolerance"), QStringLiteral("Смелость 6–45"), QStringLiteral("n"), QStringLiteral("18"));
    const QCommandLineOption addFlowerOption(QStringLiteral("add-flower"), QStringLiteral("Добавить цветок"), QStringLiteral("spec"));
    const QCommandLineOption addProductOption(QStringLiteral("add-product"), QStringLiteral("Добавить букет"), QStringLiteral("spec"));
    parser.addOptions({ tabOption, formOption, shotOption, cutOption, outOption, tolOption, addFlowerOption, addProductOption });
    parser.process(app);

    if (parser.isSet(cutOption)) {
        QString error;
        const fb::FlowerPictures pictures = fb::makeFlowerPictures(QImage(parser.value(cutOption)), true, parser.value(tolOption).toInt(), &error);
        if (pictures.sprite.isNull())
            return 1;
        const QString out = parser.value(outOption);
        return pictures.sprite.save(out) && pictures.thumb.save(out + QStringLiteral(".thumb.jpg"), "JPG", 90) ? 0 : 1;
    }

    // --add-flower "Название|цена|фото" и --add-product "Название|цена|описание|фото" — наполнить магазин без окна
    if (parser.isSet(addFlowerOption) || parser.isSet(addProductOption)) {
        ShopServer shop;
        QString error;
        for (const QString& v : parser.values(addFlowerOption)) {
            const QStringList f = v.split('|');
            error += shop.addFlower(f.value(0), f.value(1), false, QUrl::fromLocalFile(f.value(2)).toString(), true);
        }
        for (const QString& v : parser.values(addProductOption)) {
            const QStringList f = v.split('|');
            error += shop.addProduct({ { "name", f.value(0) }, { "price", f.value(1) }, { "details", f.value(2) },
                                       { "photoUrl", QUrl::fromLocalFile(f.value(3)).toString() }, { "today", true } });
        }
        if (!error.isEmpty())
            qWarning("%s", qPrintable(error));
        return error.isEmpty() ? 0 : 1;
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("FlowerBoxServer", "Panel");
    if (engine.rootObjects().isEmpty())
        return -1;

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window && parser.isSet(tabOption))
        window->setProperty("tab", parser.value(tabOption).toInt());
    if (window && parser.isSet(formOption))
        QMetaObject::invokeMethod(window, "openForm", Q_ARG(QVariant, parser.value(formOption)));
    if (window && parser.isSet(shotOption)) {
        const QString file = parser.value(shotOption);
        QTimer::singleShot(1500, window, [window, file] {
            window->grabWindow().save(file);
            QCoreApplication::exit(0);
        });
    }
    return app.exec();
}
