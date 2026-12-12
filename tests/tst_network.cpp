#include <QPainter>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest>

#include "models/Shop.h"
#include "server/ShopServer.h"

// Сквозная проверка: приложение (Shop + ApiClient) работает с настоящим сервером (ShopServer)
// по HTTP на localhost — цветы и букеты флориста, вход по коду и паролю, заказ и его статус, чат, отзывы.
class TestNetwork : public QObject {
    Q_OBJECT

private:
    ShopServer* server = nullptr;
    Shop* shop = nullptr;
    QString poppy, rose, euca;   // id цветов, которые добавил флорист

    // фото «цветка»: бутон нужного цвета и зелёный стебель на белом фоне
    static QString photo(const QColor& color)
    {
        QImage img(300, 500, QImage::Format_RGB32);
        img.fill(Qt::white);
        QPainter painter(&img);
        painter.fillRect(145, 120, 10, 330, QColor(60, 140, 60));
        painter.setBrush(color);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPoint(150, 110), 60, 60);
        painter.end();
        const QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                                 .filePath(QStringLiteral("tst_flower_%1.png").arg(color.name().mid(1)));
        img.save(path);
        return QUrl::fromLocalFile(path).toString();
    }
    QString lastFlowerId() const { return server->builder().value("flowers").toList().last().toMap().value("id").toString(); }
    static QVariantList stems(const QString& id, int count) { return { QVariantMap { { "sprite", id }, { "count", count } } }; }
    static const fb::Product* byName(const QString& name)
    {
        const auto& list = fb::products();
        const auto it = std::find_if(list.begin(), list.end(), [&](const fb::Product& p) { return p.name == name; });
        return it == list.end() ? nullptr : &*it;
    }

private slots:
    void initTestCase()
    {
        // отдельные чистые данные, чтобы не трогать настоящие
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("FlowerBoxTest"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_network"));
        QSettings().clear();
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).removeRecursively();

        server = new ShopServer(this);
        QVERIFY2(server->running(), "порт 8080 занят — закройте FlowerBox Сервер перед тестом");
        QSettings().setValue("server/url", "http://localhost:8080");
        shop = new Shop(this);
        QTRY_VERIFY_WITH_TIMEOUT(shop->api()->online(), 5000);
    }

    void startsEmpty()
    {
        // ни букетов, ни цветов, пока флорист их не добавит
        QVERIFY(server->products().isEmpty());
        QVERIFY(server->builder().value("flowers").toList().isEmpty());
        QVERIFY(fb::products().isEmpty());
        QCOMPARE(shop->builder()->flowers()->rowCount(), 0);
    }

    void floristAddsFlowers()
    {
        const QString red = photo(QColor(210, 30, 50));
        QVERIFY(!server->addFlower(QString(), QStringLiteral("5"), false, red, true).isEmpty());             // нет названия
        QVERIFY(!server->addFlower(QStringLiteral("Мак"), QStringLiteral("abc"), false, red, true).isEmpty()); // цена не число
        QVERIFY(!server->addFlower(QStringLiteral("Мак"), QStringLiteral("0"), false, red, true).isEmpty());   // цена 0
        QVERIFY(!server->addFlower(QStringLiteral("Мак"), QStringLiteral("5"), false, QString(), true).isEmpty()); // нет фото
        QCOMPARE(server->addFlower(QStringLiteral("Мак"), QStringLiteral("5"), false, red, true), QString());
        poppy = lastFlowerId();
        QVERIFY(!server->addFlower(QStringLiteral("мак"), QStringLiteral("5"), false, red, true).isEmpty());   // уже есть
        QCOMPARE(server->addFlower(QStringLiteral("Роза алая"), QStringLiteral("7"), false, photo(QColor(230, 90, 140)), true), QString());
        rose = lastFlowerId();
        QCOMPARE(server->addFlower(QStringLiteral("Эвкалипт"), QStringLiteral("3"), true, photo(QColor(90, 160, 120)), true), QString());
        euca = lastFlowerId();
        QVERIFY(fb::isCustomFlower(poppy) && poppy != rose && rose != euca);
        // цвет точки в мозаике — по фото: мак красный, эвкалипт зелёный (стебель не в счёт)
        const QColor poppyDot(server->builder().value("flowers").toList()[0].toMap().value("color").toString());
        const QColor eucaDot(server->builder().value("flowers").toList()[2].toMap().value("color").toString());
        QVERIFY(poppyDot.isValid() && poppyDot.red() > 150 && poppyDot.green() < 80);
        QVERIFY(eucaDot.isValid() && eucaDot.green() > eucaDot.red());

        // в приложении цветы появляются в «Собери сам» вместе с фото
        shop->api()->reconnect();
        QTRY_COMPARE_WITH_TIMEOUT(shop->builder()->flowers()->rowCount(), 3, 5000);
        QCOMPARE(shop->builder()->flowers()->items().first().id, poppy);
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(QUrl(fb::spriteUrl(euca)).toLocalFile()), 5000);
        // и квадратное фото бутона для списка
        QTRY_VERIFY_WITH_TIMEOUT(fb::thumbUrl(poppy).endsWith(QLatin1String("_t.jpg")), 5000);
    }

    void floristAddsBouquets()
    {
        QVariantMap form { { "name", QStringLiteral("Маковое поле") }, { "price", QStringLiteral("0") }, { "pack", "paper" }, { "color", 1 } };
        QVERIFY(!server->addProduct(form).isEmpty());                        // цена 0
        form["price"] = QStringLiteral("80");
        QCOMPARE(server->addProduct(form), QStringLiteral("Выберите фото букета"));
        form["flowers"] = stems(euca, 3);
        QCOMPARE(server->addProduct(form), QStringLiteral("Выберите фото букета"));   // одна зелень
        form["flowers"] = stems(poppy, 7) + stems(euca, 2);
        form["oldPrice"] = QStringLiteral("50");
        QCOMPARE(server->addProduct(form), QStringLiteral("Старая цена должна быть больше новой"));
        form["oldPrice"] = QStringLiteral("95");
        QCOMPARE(server->addProduct(form), QString());
        QVERIFY(!server->addProduct(form).isEmpty());                        // такое название уже есть

        QCOMPARE(server->addProduct({ { "name", QStringLiteral("Алые розы") }, { "price", "120" }, { "flowers", stems(rose, 9) },
                                      { "pack", "box" }, { "color", 2 }, { "tag", "hit" } }), QString());
        QCOMPARE(server->addProduct({ { "name", QStringLiteral("Мини") }, { "price", "30" }, { "flowers", stems(rose, 3) },
                                      { "pack", "paper" }, { "color", 0 } }), QString());

        shop->api()->reconnect();
        QTRY_COMPARE_WITH_TIMEOUT(int(fb::products().size()), 3, 5000);
        const fb::Product* poppies = byName(QStringLiteral("Маковое поле"));
        QVERIFY(poppies);
        QCOMPARE(poppies->price, 80);
        QCOMPARE(poppies->tag, QStringLiteral("sale"));
        QCOMPARE(poppies->greens.size(), 1);
        // категория — по названию цветка: «Роза алая» попадает в розы
        QVERIFY(byName(QStringLiteral("Алые розы"))->categories.contains(QStringLiteral("rose")));
        QVERIFY(!shop->product(poppies->id).value("preview").toMap().value("layout").toList().isEmpty());
    }

    void bouquetWithRealPhoto()
    {
        // фото букета: без цветов в составе, только настоящий снимок и описание
        QImage shot(900, 1200, QImage::Format_RGB32);
        shot.fill(QColor(240, 200, 210));
        const QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath("tst_bouquet.jpg");
        QVERIFY(shot.save(path));
        const QString url = QUrl::fromLocalFile(path).toString();

        QVariantMap form { { "name", QStringLiteral("Нежность") }, { "price", "150" }, { "photoUrl", url } };
        QCOMPARE(server->addProduct(form), QStringLiteral("Напишите короткое описание букета"));
        form["details"] = QStringLiteral("15 пионовидных роз");
        QCOMPARE(server->addProduct(form), QString());
        QVERIFY(!server->addProduct({ { "name", QStringLiteral("Кривое фото") }, { "price", "10" }, { "details", "x" },
                                      { "photoUrl", QStringLiteral("file:///no/such.jpg") } }).isEmpty());

        // приложение скачивает фото и показывает его вместо рисунка
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(byName(QStringLiteral("Нежность")), 5000);
        const int id = byName(QStringLiteral("Нежность"))->id;
        QTRY_VERIFY_WITH_TIMEOUT(!shop->product(id).value("preview").toMap().value("photo").toString().isEmpty(), 5000);

        // фото можно заменить; букет из цветов тоже получает фото
        const int poppies = byName(QStringLiteral("Маковое поле"))->id;
        QCOMPARE(server->setProductPhoto(poppies, url), QString());
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(!shop->product(poppies).value("preview").toMap().value("photo").toString().isEmpty(), 5000);
        server->setProductHidden(id, true);
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(!byName(QStringLiteral("Нежность")), 5000);
    }

    void catalogFromServer()
    {
        const int id = byName(QStringLiteral("Алые розы"))->id;
        server->updateProduct(id, 99, 0, true);
        shop->api()->reconnect();
        QTRY_COMPARE_WITH_TIMEOUT(shop->product(id).value("price").toInt(), 99, 5000);
    }

    void loginByCode()
    {
        // без бота код в ответе не отдаётся: иначе вошёл бы любой, кто знает чужой номер
        QSignalSpy refused(shop, &Shop::loginCode);
        shop->startLogin(QStringLiteral("+375 29 111-22-33"));
        QTRY_COMPARE_WITH_TIMEOUT(refused.count(), 1, 5000);
        QVERIFY(refused[0][0].toString().isEmpty() && !refused[0][3].toString().isEmpty());

        server->setDemoCodes(true);   // режим проверки: код приходит в ответе
        QSignalSpy code(shop, &Shop::loginCode);
        shop->startLogin(QStringLiteral("+375 29 111-22-33"));
        QTRY_COMPARE_WITH_TIMEOUT(code.count(), 1, 5000);
        QCOMPARE(code[0][0].toString(), QStringLiteral("demo"));
        // второй код сразу не выдаётся
        shop->startLogin(QStringLiteral("+375 29 111-22-33"));
        QTRY_COMPARE_WITH_TIMEOUT(code.count(), 2, 5000);
        QVERIFY(code[1][0].toString().isEmpty());

        QSignalSpy done(shop, &Shop::loginFinished);
        shop->verifyLogin(QStringLiteral("+375291112233"), QStringLiteral("0000"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 1, 5000);
        QVERIFY(!done[0][0].toBool());
        shop->verifyLogin(QStringLiteral("+375291112233"), code[0][2].toString());
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 2, 5000);
        QVERIFY(done[1][0].toBool());
        QVERIFY(!shop->api()->token().isEmpty());
    }

    void registerAndPasswordLogin()
    {
        QSignalSpy done(shop, &Shop::loginFinished);
        // тестовые данные только для этого локального теста
        shop->registerUser(QStringLiteral("Тест"), QStringLiteral("+375 29 555-00-11"), QStringLiteral("short"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 1, 5000);
        QVERIFY(!done[0][0].toBool());   // пароль короче 6 символов

        shop->registerUser(QStringLiteral("Тест"), QStringLiteral("+375 29 555-00-11"), QStringLiteral("test-pass-1"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 2, 5000);
        QVERIFY(done[1][0].toBool());
        QCOMPARE(done[1][2].toString(), QStringLiteral("Тест"));

        shop->registerUser(QStringLiteral("Другой"), QStringLiteral("+375295550011"), QStringLiteral("test-pass-2"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 3, 5000);
        QVERIFY(!done[2][0].toBool());   // номер уже занят

        shop->loginWithPassword(QStringLiteral("+375295550011"), QStringLiteral("wrong-pass"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 4, 5000);
        QVERIFY(!done[3][0].toBool());
        shop->loginWithPassword(QStringLiteral("+375295550011"), QStringLiteral("test-pass-1"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 5, 5000);
        QVERIFY(done[4][0].toBool());
        QVERIFY(server->users().size() >= 1);

        // подбор пароля: после пяти ошибок подряд даже верный пароль не принимается
        for (int i = 0; i < ShopServer::kLoginTries; ++i)
            shop->loginWithPassword(QStringLiteral("+375295550011"), QStringLiteral("guess-%1").arg(i));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 5 + ShopServer::kLoginTries, 8000);
        shop->loginWithPassword(QStringLiteral("+375295550011"), QStringLiteral("test-pass-1"));
        QTRY_COMPARE_WITH_TIMEOUT(done.count(), 6 + ShopServer::kLoginTries, 5000);
        QVERIFY(!done.last()[0].toBool());
        QVERIFY(done.last()[3].toString().contains(QStringLiteral("Слишком много попыток")));
    }

    void floristManagesCatalogAndBuilder()
    {
        const int mini = byName(QStringLiteral("Мини"))->id;
        const int roses = byName(QStringLiteral("Алые розы"))->id;
        server->setProductHidden(mini, true);
        server->setProductHome(roses, false);
        server->setFlowerEnabled(poppy, false);
        server->setFlowerPrice(rose, 9);
        server->setPackEnabled(QStringLiteral("box"), false);
        server->setColorEnabled(0, false);
        shop->api()->reconnect();

        QTRY_COMPARE_WITH_TIMEOUT(int(fb::products().size()), 2, 5000);
        QVERIFY(!fb::findProduct(mini));
        QVERIFY(!fb::findProduct(roses)->home);
        QTRY_VERIFY_WITH_TIMEOUT(!shop->builder()->packs().contains(QStringLiteral("box")), 5000);
        const auto& items = shop->builder()->flowers()->items();
        QVERIFY(std::none_of(items.begin(), items.end(), [&](const auto& f) { return f.id == poppy; }));
        QCOMPARE(std::find_if(items.begin(), items.end(), [&](const auto& f) { return f.id == rose; })->price, 9);
        QVERIFY(shop->builder()->colorIndex() != 0);

        server->setProductHidden(mini, false);
        server->setFlowerEnabled(poppy, true);
    }

    void typedCountIsClamped()
    {
        FlowerListModel model;
        model.apply({ { rose, QStringLiteral("Роза"), 6, false, "роза", "розы", "роз", true } });
        model.setCount(0, 12);
        QCOMPARE(model.stems(), 12);
        QCOMPARE(model.sum(), 72);
        model.setCount(0, 500);
        QCOMPARE(model.stems(), FlowerListModel::kMaxPerType);
        model.setCount(0, -3);
        QCOMPARE(model.stems(), 0);
    }

    void orderStatusFromFlorist()
    {
        const int poppies = byName(QStringLiteral("Маковое поле"))->id;
        shop->addToCart(poppies);
        // свой букет: 5 роз по 9 BYN в бумаге (2 листа по 2 BYN) = 49 BYN
        FlowerListModel* flowers = shop->builder()->flowers();
        for (int r = 0; r < flowers->rowCount(); ++r)
            if (flowers->items()[r].id == rose)
                flowers->setCount(r, 5);
        while (shop->builder()->stepName() != QLatin1String("color"))
            shop->builder()->next();
        QCOMPARE(shop->builder()->total(), 49);
        shop->cart()->addBouquet(shop->builder());
        QCOMPARE(shop->cart()->goods(), 80 + 49);

        // флорист поднял цену, пока букет лежал в корзине: заказ по старой сумме сервер не принимает,
        // корзина пересчитывается, и со второй попытки заказ проходит по новой цене
        server->updateProduct(poppies, 90, 0, true);
        QSignalSpy failed(shop, &Shop::orderFailed);
        QSignalSpy placed(shop, &Shop::orderPlaced);
        shop->placeOrder("завтра 9–11", "Мама", "ул. Лесная, 7", "С днём рождения!", "Наличными курьеру", "+375291234567");
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QVERIFY(failed[0][0].toString().contains(QStringLiteral("Цены изменились")));
        QVERIFY(server->orders().isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(shop->cart()->goods(), 90 + 49, 5000);

        // неверный получатель отклоняется и на сервере
        shop->placeOrder("завтра 9–11", "12345", "ул. Лесная, 7", "", "Наличными курьеру");
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 2, 5000);

        shop->placeOrder("завтра 9–11", "Мама", "ул. Лесная, 7", "С днём рождения!", "Наличными курьеру", "+375291234567");
        QTRY_COMPARE_WITH_TIMEOUT(placed.count(), 1, 5000);
        const int number = placed[0][0].toInt();
        QVERIFY(number >= 2001);
        QCOMPARE(server->orders().size(), 1);
        QCOMPARE(server->orders()[0].toMap().value("total").toDouble(), 139.0);   // 90 + 49, доставка бесплатная
        QCOMPARE(server->orders()[0].toMap().value("recipientPhone").toString(), QStringLiteral("+375291234567"));
        QCOMPARE(shop->cart()->count(), 0);

        // флорист в панели ставит «В пути» — приложение узнаёт об этом при опросе
        server->setStatus(number, 2);
        QTRY_COMPARE_WITH_TIMEOUT(shop->order(number).value("status").toInt(), 2, 10000);
        QVERIFY(shop->order(number).value("minutesLeft").toInt() > 0);
    }

    void shopSettingsAndSlots()
    {
        const auto form = [](const QString& phone, int open, int close) {
            return QVariantMap { { "name", QStringLiteral("Флора") }, { "phone", phone }, { "address", QStringLiteral("Минск") },
                                 { "openHour", open }, { "closeHour", close }, { "deliveryMinutes", 40 }, { "prepareMinutes", 60 } };
        };
        QVERIFY(!server->setShop(form(QStringLiteral("12"), 10, 20)).isEmpty());                    // не телефон
        QVERIFY(!server->setShop(form(QStringLiteral("+375 17 123-45-67"), 20, 21)).isEmpty());     // меньше одного интервала
        QCOMPARE(server->setShop(form(QStringLiteral("+375 17 123-45-67"), 10, 20)), QString());

        // настройки из панели доходят до приложения: контакты и интервалы по часам работы
        shop->refreshInfo();
        QTRY_COMPARE_WITH_TIMEOUT(shop->info().value("name").toString(), QStringLiteral("Флора"), 5000);
        QCOMPARE(shop->info().value("hours").toString(), QStringLiteral("10:00–20:00"));
        QCOMPARE(shop->info().value("phone").toString(), QStringLiteral("+375 17 123-45-67"));
        const QStringList offered = shop->info().value("slots").toStringList();
        QVERIFY(offered.contains(QStringLiteral("Завтра 10–12")) && offered.contains(QStringLiteral("Завтра 18–20")));
        QVERIFY(!offered.contains(QStringLiteral("Завтра 20–22")));

        // время не из предложенных магазином сервер не принимает
        QVERIFY(byName(QStringLiteral("Мини")));
        shop->cart()->clear();
        shop->addToCart(byName(QStringLiteral("Мини"))->id);
        QSignalSpy failed(shop, &Shop::orderFailed);
        shop->placeOrder("завтра 3–5", "Мама", "ул. Лесная, 7", "", "Наличными курьеру");
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QVERIFY(failed[0][0].toString().contains(QStringLiteral("На это время")));
    }

    void cancelAndRepeat()
    {
        const int before = server->orders().size();
        QSignalSpy placed(shop, &Shop::orderPlaced);
        QSignalSpy cancelled(shop, &Shop::orderCancelled);
        shop->placeOrder("завтра 10–12", "Мама", "ул. Лесная, 7", "", "Наличными курьеру");
        QTRY_COMPARE_WITH_TIMEOUT(placed.count(), 1, 5000);
        const int number = placed[0][0].toInt();
        QCOMPARE(server->orders().size(), before + 1);
        QCOMPARE(shop->cart()->count(), 0);

        // пока букет не собран, покупатель отменяет заказ сам
        shop->cancelOrder(number);
        QTRY_COMPARE_WITH_TIMEOUT(cancelled.count(), 1, 5000);
        QVERIFY(cancelled[0][0].toBool());
        QCOMPARE(shop->order(number).value("status").toInt(), 4);
        QCOMPARE(server->orders()[0].toMap().value("status").toInt(), 4);

        // повтор кладёт в корзину те же букеты
        QCOMPARE(shop->repeatOrder(number), 1);
        QCOMPARE(shop->cart()->count(), 1);
        QCOMPARE(shop->repeatOrder(999999), 0);

        // собранный букет отменить уже нельзя
        shop->placeOrder("завтра 10–12", "Мама", "ул. Лесная, 7", "", "Наличными курьеру");
        QTRY_COMPARE_WITH_TIMEOUT(placed.count(), 2, 5000);
        const int second = placed[1][0].toInt();
        server->setStatus(second, 1);
        shop->cancelOrder(second);
        QTRY_COMPARE_WITH_TIMEOUT(cancelled.count(), 2, 5000);
        QVERIFY(!cancelled[1][0].toBool());
        QCOMPARE(server->orders()[0].toMap().value("status").toInt(), 1);
    }

    void floristEditsBouquet()
    {
        // букет только с фото: без состава и упаковки, разделы каталога — по словам в описании
        QVERIFY(!server->addProduct({ { "name", QStringLiteral("Зефир") }, { "price", "70" },
                                      { "details", QStringLiteral("15 розовых пионов") } }).isEmpty());   // нет фото
        QCOMPARE(server->addProduct({ { "name", QStringLiteral("Зефир") }, { "price", "70" },
                                      { "details", QStringLiteral("15 розовых пионов в коробке") },
                                      { "photoUrl", QUrl::fromLocalFile(QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath("tst_bouquet.jpg")).toString() } }), QString());
        const QVariantMap added = server->products().last().toMap();
        const int id = added.value("id").toInt();
        QCOMPARE(added.value("categories").toStringList(), (QStringList { "peony", "box" }));   // «розовых» — не розы
        QVERIFY(!added.value("photo").toString().isEmpty());

        QVERIFY(!server->editProduct(id, { { "name", QString() }, { "details", QStringLiteral("пионы") }, { "price", "70" } }).isEmpty());
        QVERIFY(!server->editProduct(id, { { "name", QStringLiteral("Мини") }, { "details", QStringLiteral("пионы") }, { "price", "70" } }).isEmpty());
        QCOMPARE(server->editProduct(id, { { "name", QStringLiteral("Зефир люкс") }, { "details", QStringLiteral("25 роз и пионы") },
                                           { "price", "150" }, { "oldPrice", "180" }, { "occasions", QStringList { "date" } } }), QString());
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(byName(QStringLiteral("Зефир люкс")), 5000);
        const fb::Product* p = byName(QStringLiteral("Зефир люкс"));
        QCOMPARE(p->price, 150);
        QCOMPARE(p->oldPrice, 180);
        QCOMPARE(p->tag, QStringLiteral("sale"));
        QCOMPARE(p->categories, (QStringList { "rose", "peony" }));

        // стереть насовсем можно только букет, уже удалённый из каталога
        QVERIFY(!server->deleteProduct(id).isEmpty());
        server->setProductHidden(id, true);
        QCOMPARE(server->deleteProduct(id), QString());
        const QVariantList left = server->products();
        QVERIFY(std::none_of(left.begin(), left.end(), [&](const QVariant& v) { return v.toMap().value("id").toInt() == id; }));
    }

    void chatWithFlorist()
    {
        QVERIFY(shop->sendChat(QStringLiteral("Где мой заказ?"), QStringLiteral("Анна")));
        QTRY_COMPARE_WITH_TIMEOUT(server->chats().size(), 1, 5000);
        const QString client = server->chats()[0].toMap().value("client").toString();
        server->reply(client, QStringLiteral("Курьер уже едет!"));
        QTRY_VERIFY_WITH_TIMEOUT(!shop->chat().isEmpty() && shop->chat().last().toMap().value("from") == "florist", 10000);
    }

    void sharedReviews()
    {
        const int id = byName(QStringLiteral("Маковое поле"))->id;
        const int before = server->reviews().size();
        QVERIFY(!shop->addReview(id, 5, QStringLiteral("ок"), QStringLiteral("Анна")));   // слишком короткий
        QVERIFY(shop->addReview(id, 4, QStringLiteral("Очень красиво"), QStringLiteral("Анна")));
        QTRY_COMPARE_WITH_TIMEOUT(server->reviews().size(), before + 1, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!shop->reviews(id).isEmpty() && shop->reviews(id).first().toMap().value("mine").toBool(), 5000);
        // оценка букета считается только по настоящим отзывам
        QTRY_COMPARE_WITH_TIMEOUT(shop->product(id).value("reviews").toInt(), 1, 5000);
        QCOMPARE(shop->product(id).value("rating").toDouble(), 4.0);
    }

    void floristDeletesFlower()
    {
        // пока цветок есть в букете, удалить его нельзя
        QVERIFY(!server->deleteFlower(poppy).isEmpty());
        server->setProductHidden(byName(QStringLiteral("Маковое поле"))->id, true);
        QCOMPARE(server->deleteFlower(poppy), QString());
        QVERIFY(!server->deleteFlower(QStringLiteral("tulip")).isEmpty());   // чужой id
        // новый цветок не получает номер удалённого: у покупателей могло остаться его фото
        QCOMPARE(server->addFlower(QStringLiteral("Ромашка"), QStringLiteral("2"), false, photo(Qt::yellow), true), QString());
        QVERIFY(lastFlowerId() != poppy);
    }

    void offlineChatQueuesUntilServerReconnects()
    {
        const int beforeMsgs = server->chats()[0].toMap().value("messages").toList().size();

        // выключаем сервер: связи действительно нет
        delete server;
        server = nullptr;
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(!shop->api()->online(), 5000);

        // без связи оба сообщения сразу отправляются в чат локально и встают в очередь
        QVERIFY(shop->sendChat(QStringLiteral("Добавьте открытку, пожалуйста"), QStringLiteral("Анна")));
        QVERIFY(shop->sendChat(QStringLiteral("И ленту пудрового цвета"), QStringLiteral("Анна")));
        QVERIFY(shop->chat().last().toMap().value("pending").toBool());

        // сервер снова включается — сообщения автоматически доходят в том же порядке
        server = new ShopServer(this);
        QVERIFY(server->running());
        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(shop->api()->online(), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(server->chats()[0].toMap().value("messages").toList().size(), beforeMsgs + 2, 6000);
        const QVariantList msgs = server->chats()[0].toMap().value("messages").toList();
        QCOMPARE(msgs[msgs.size() - 2].toMap().value("text").toString(), QStringLiteral("Добавьте открытку, пожалуйста"));
        QCOMPARE(msgs.last().toMap().value("text").toString(), QStringLiteral("И ленту пудрового цвета"));
        QTRY_VERIFY_WITH_TIMEOUT(!shop->chat().last().toMap().value("pending").toBool(), 5000);
    }

    void customBouquetGeneratesStudioPhoto()
    {
        // проверяем генерацию студийного фото своего букета на настоящих фото цветов во всех 3 типах упаковки
        server->setPackEnabled(QStringLiteral("box"), true);
        server->setColorEnabled(0, true);

        const QString realRose0 = QStringLiteral("D:/УЧЕБА/ЖЦРПО/zhr/laba1zhr/SDLC/фото цветов/роза_красная.jpg");
        const QString realRose1 = QStringLiteral("D:/УЧЕБА/ЖЦРПО/zhr/laba1zhr/SDLC/фото цветов/роза_пионовидная.jpg");
        const QString realRose2 = QStringLiteral("D:/УЧЕБА/ЖЦРПО/zhr/laba1zhr/SDLC/фото цветов/роза_белая.jpg");
        if (QFileInfo::exists(realRose0) && QFileInfo::exists(realRose1) && QFileInfo::exists(realRose2)) {
            QCOMPARE(server->addFlower(QStringLiteral("Роза красная"), QStringLiteral("8"), false,
                                       QUrl::fromLocalFile(realRose0).toString(), true), QString());
            QCOMPARE(server->addFlower(QStringLiteral("Роза пионовидная"), QStringLiteral("9"), false,
                                       QUrl::fromLocalFile(realRose1).toString(), true), QString());
            QCOMPARE(server->addFlower(QStringLiteral("Роза сливочная"), QStringLiteral("8"), false,
                                       QUrl::fromLocalFile(realRose2).toString(), true), QString());
        }

        shop->api()->reconnect();
        QTRY_VERIFY_WITH_TIMEOUT(shop->builder()->packs().contains(QStringLiteral("box")), 5000);
        const int totalRows = shop->builder()->flowers()->rowCount();
        QVERIFY(totalRows >= 3);
        const QString lastId = shop->builder()->flowers()->items().last().id;
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(QUrl(fb::spriteUrl(lastId)).toLocalFile()), 5000);

        shop->builder()->reset();
        FlowerListModel* fl = shop->builder()->flowers();
        fl->setCount(totalRows - 3, 6);
        fl->setCount(totalRows - 2, 5);
        fl->setCount(totalRows - 1, 4);

        for (const QPair<QString, int>& cfg : {
                 qMakePair(QStringLiteral("paper"), 1),
                 qMakePair(QStringLiteral("paper"), 7),
                 qMakePair(QStringLiteral("box"), 1),
                 qMakePair(QStringLiteral("box"), 2),
                 qMakePair(QStringLiteral("basket"), 0),
                 qMakePair(QStringLiteral("basket"), 3),
             }) {
            shop->builder()->setPack(cfg.first);
            shop->builder()->setColorIndex(cfg.second);
            const QString url = shop->builder()->generatePhoto();
            QVERIFY2(!url.isEmpty(), qPrintable(cfg.first));
            const QString local = QUrl(url).toLocalFile();
            QVERIFY(QFileInfo::exists(local));
            const QImage rendered(local);
            QCOMPARE(rendered.width(), 720);
            QCOMPARE(rendered.height(), 720);
        }

        shop->cart()->clear();
        shop->cart()->addBouquet(shop->builder());
        QCOMPARE(shop->cart()->count(), 1);
        const QVariantMap prev = shop->cart()->index(0).data(CartModel::PreviewRole).toMap();
        QVERIFY(!prev.value(QStringLiteral("photo")).toString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestNetwork)
#include "tst_network.moc"
