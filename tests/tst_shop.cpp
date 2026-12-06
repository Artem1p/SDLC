#include <QtTest>

#include "core/BouquetLayout.h"
#include "core/Catalog.h"
#include "core/Delivery.h"
#include "core/Flowers.h"
#include "core/Packaging.h"
#include "core/Pricing.h"
#include "core/Validation.h"

// Проверки каталога, корзины (REQ-FUNC-003, REQ-FUNC-008) и картинки букета (REQ-FUNC-005)
class TestShop : public QObject {
    Q_OBJECT

private:
    static int headsOf(const QList<fb::Placed>& layout)
    {
        return int(std::count_if(layout.begin(), layout.end(), [](const fb::Placed& p) {
            return p.sprite != QLatin1String("leaf") && p.sprite != QLatin1String("euca") && p.sprite != QLatin1String("gyps");
        }));
    }

    // примерный каталог только для проверок фильтров и картинок: в приложении букеты добавляет флорист
    static QList<fb::Product> sampleCatalog()
    {
        const auto S = [](const char* s) { return QString::fromUtf8(s); };
        return {
            { 0, S("Пионовое облако"), 129, 159, { "peony" }, "hit", true, 0, 0, 10,
              S("5 пионов, 2 розы · эвкалипт"), "#fff1f5", "#ffdbe6", { "bday", "date" },
              { S("Пионы × 5"), S("Розы розовые × 2"), S("Эвкалипт"), S("Пудровая бумага") },
              { { "peony", 5 }, { "rosePink", 2 } }, { { "euca", 2 } }, "paper", 0 },
            { 1, S("Розовый закат"), 95, 0, { "rose" }, "", true, 0, 0, 9,
              S("9 роз · крафт"), "#fff6ef", "#ffe3d3", { "date", "bday" },
              { S("Розы красные × 4"), S("Розы оранжевые × 3"), S("Розы розовые × 2"), S("Эвкалипт"), S("Крафт") },
              { { "roseRed", 4 }, { "roseOrange", 3 }, { "rosePink", 2 } }, { { "euca", 1 } }, "paper", 3 },
            { 2, S("Лавандовый сон"), 145, 0, { "box", "mix" }, "new", false, 0, 0, 7,
              S("Розы и пион · коробка"), "#f6f0ff", "#e7dcfa", { "bday", "wed" },
              { S("Розы белые × 3"), S("Розы розовые × 3"), S("Пион × 1"), S("Эвкалипт"), S("Лавандовая коробка") },
              { { "roseWhite", 3 }, { "rosePink", 3 }, { "peony", 1 } }, { { "euca", 2 } }, "box", 4 },
            { 3, S("Весенний тюльпан"), 49, 0, { "tulip" }, "", true, 0, 0, 8,
              S("9 тюльпанов"), "#fff1f5", "#ffe0ea", { "march", "bday" },
              { S("Тюльпаны × 9"), S("Белая бумага") },
              { { "tulip", 9 } }, {}, "paper", 2 },
            { 4, S("Солнечное поле"), 39, 0, { "mix" }, "", true, 0, 0, 6,
              S("5 подсолнухов · гипсофила"), "#fffbea", "#fff1c2", { "sorry", "march" },
              { S("Подсолнухи × 5"), S("Гипсофила"), S("Мятная бумага") },
              { { "sunflower", 5 } }, { { "gyps", 2 } }, "paper", 5 },
            { 5, S("Белая нежность"), 89, 109, { "rose" }, "sale", false, 0, 0, 5,
              S("7 белых роз · гипсофила"), "#fffaf3", "#ffecd9", { "wed", "bday" },
              { S("Розы белые × 7"), S("Гипсофила"), S("Белая бумага") },
              { { "roseWhite", 7 } }, { { "gyps", 2 } }, "paper", 2 },
            { 6, S("Корзина «Сад»"), 165, 0, { "basket", "mix" }, "", false, 0, 0, 4,
              S("Сборный букет · корзина"), "#fff6ef", "#ffe8d8", { "bday", "wed" },
              { S("Пионы × 2"), S("Тюльпаны × 2"), S("Розы красные × 2"), S("Герберы × 2"), S("Лилия × 1"), S("Плетёная корзина") },
              { { "peony", 2 }, { "tulip", 2 }, { "roseRed", 2 }, { "gerbera", 2 }, { "lily", 1 } }, { { "euca", 2 } }, "basket", 3 },
            { 7, S("Красная классика"), 175, 0, { "rose", "box" }, "hit", true, 0, 0, 3,
              S("9 красных роз · коробка"), "#fdf0f3", "#f6d9e2", { "date" },
              { S("Розы красные × 9"), S("Шляпная коробка") },
              { { "roseRed", 9 } }, {}, "box", 7 },
            { 8, S("Мини «Улыбка»"), 35, 0, { "gerbera", "mix" }, "new", true, 0, 0, 2,
              S("Герберы и тюльпан"), "#f0f6ff", "#dde9fb", { "sorry", "march" },
              { S("Герберы × 2"), S("Тюльпан × 1"), S("Гипсофила") },
              { { "gerbera", 2 }, { "tulip", 1 } }, { { "gyps", 1 } }, "paper", 6 },
            { 9, S("Пионы в корзине"), 189, 0, { "peony", "basket" }, "", false, 0, 0, 1,
              S("6 пионов · корзина"), "#fff1f5", "#ffdbe6", { "bday", "wed" },
              { S("Пионы × 6"), S("Роза розовая × 1"), S("Эвкалипт"), S("Плетёная корзина") },
              { { "peony", 6 }, { "rosePink", 1 } }, { { "euca", 2 } }, "basket", 3 },
            { 10, S("Лилии и розы"), 139, 0, { "rose", "mix" }, "new", true, 0, 0, 6,
              S("3 лилии, 4 розы · эвкалипт"), "#fff4ec", "#ffe1cf", { "bday", "wed" },
              { S("Лилии × 3"), S("Розы оранжевые × 4"), S("Эвкалипт"), S("Крафт") },
              { { "lily", 3 }, { "roseOrange", 4 } }, { { "euca", 2 } }, "paper", 3 },
            { 11, S("Солнечные ранункулюсы"), 109, 0, { "mix" }, "", true, 0, 0, 5,
              S("7 ранункулюсов · гипсофила"), "#fffbea", "#fff0c9", { "march", "sorry" },
              { S("Ранункулюсы × 7"), S("Гипсофила"), S("Белая бумага") },
              { { "ranunculus", 7 } }, { { "gyps", 2 } }, "paper", 2 },
        };
    }

private slots:
    void initTestCase() { fb::setProducts(sampleCatalog()); }

    void filterByCategory()
    {
        const QList<int> peonies = fb::filterProducts(fb::products(), "peony", {}, {}, 200, false, "pop");
        QCOMPARE(peonies.size(), 2);
        for (int i : peonies)
            QVERIFY(fb::products()[i].categories.contains("peony"));
    }

    void searchFindsByFlowerWord()
    {
        // «тюльпан» есть в названии одного букета и в составе другого
        QCOMPARE(fb::filterProducts(fb::products(), "all", {}, QStringLiteral("ТЮЛЬПАН"), 200, false, "pop").size(), 2);
    }

    void sortCheapFirst()
    {
        const QList<int> rows = fb::filterProducts(fb::products(), "all", {}, {}, 200, false, "cheap");
        for (int k = 1; k < rows.size(); ++k)
            QVERIFY(fb::products()[rows[k - 1]].price <= fb::products()[rows[k]].price);
    }

    void priceAndTodayFilters()
    {
        for (int i : fb::filterProducts(fb::products(), "all", {}, {}, 90, true, "pop")) {
            QVERIFY(fb::products()[i].price <= 90);
            QVERIFY(fb::products()[i].today);
        }
    }

    void promo()
    {
        QCOMPARE(fb::promoPercent(QStringLiteral(" flower10 ")), 10);
        QCOMPARE(fb::promoPercent(QStringLiteral("FLOWER20")), 0);
    }

    void cartTotals_data()
    {
        QTest::addColumn<int>("goods");
        QTest::addColumn<int>("percent");
        QTest::addColumn<int>("delivery");
        QTest::addColumn<int>("discountCents");
        QTest::addColumn<int>("totalCents");
        QTest::newRow("пусто — без доставки") << 0 << 0 << 0 << 0 << 0;
        QTest::newRow("49 BYN — доставка платная") << 49 << 0 << 10 << 0 << 5900;
        QTest::newRow("100 BYN — доставка бесплатная") << 100 << 0 << 0 << 0 << 10000;
        // 10% от 95 — ровно 9,50, а не округлённые 10 BYN
        QTest::newRow("10% от 95 BYN") << 95 << 10 << 10 << 950 << 9550;
        // доставку считаем по сумме до скидки: промокод не делает её платной
        QTest::newRow("скидка не отменяет бесплатную доставку") << 105 << 10 << 0 << 1050 << 9450;
        QTest::newRow("10% от 340 BYN") << 340 << 10 << 0 << 3400 << 30600;
    }
    void cartTotals()
    {
        QFETCH(int, goods);
        QFETCH(int, percent);
        QFETCH(int, delivery);
        QFETCH(int, discountCents);
        QFETCH(int, totalCents);
        const fb::CartTotals t = fb::cartTotals(goods, percent);
        QCOMPARE(t.delivery, delivery);
        QCOMPARE(t.discountCents, discountCents);
        QCOMPARE(t.totalCents, totalCents);
    }

    void sizes()
    {
        const auto s = fb::sizeOptions(*fb::findProduct(0));
        QCOMPARE(s.size(), 3);
        QCOMPARE(s[1].price, 129);
        QVERIFY(s[0].price < s[1].price && s[1].price < s[2].price);
    }

    void occasionFilter()
    {
        for (int i : fb::filterProducts(fb::products(), "all", "date", {}, 200, false, "pop"))
            QVERIFY(fb::products()[i].occasions.contains("date"));
    }

    void plural()
    {
        QCOMPARE(fb::plural(1, "роза", "розы", "роз"), QStringLiteral("роза"));
        QCOMPARE(fb::plural(3, "роза", "розы", "роз"), QStringLiteral("розы"));
        QCOMPARE(fb::plural(11, "роза", "розы", "роз"), QStringLiteral("роз"));
        QCOMPARE(fb::plural(22, "роза", "розы", "роз"), QStringLiteral("розы"));
    }

    void emptyBouquetHasNoPicture()
    {
        QVERIFY(fb::bouquetLayout({ { "roseRed", 0 } }, { { "euca", 0 } }, "mix").isEmpty());
    }

    void headsAreCapped()
    {
        // 51 роза — на картинке не больше 15 головок
        const auto layout = fb::bouquetLayout({ { "roseRed", 51 } }, {}, "mix");
        QCOMPARE(headsOf(layout), fb::kVisibleHeads);
    }

    void everyTypeIsVisible()
    {
        // 30 роз и 1 пион: пион всё равно виден на картинке
        const auto layout = fb::bouquetLayout({ { "roseRed", 30 }, { "peony", 1 } }, {}, "mix");
        QVERIFY(std::any_of(layout.begin(), layout.end(), [](const fb::Placed& p) { return p.sprite == "peony"; }));
    }

    void centerArrangement()
    {
        // «в центре»: самое центральное место занимает первый вид
        const auto layout = fb::bouquetLayout({ { "peony", 2 }, { "roseRed", 6 } }, {}, "center");
        const auto center = std::find_if(layout.begin(), layout.end(), [](const fb::Placed& p) { return p.x == 100 && p.y == 88; });
        QVERIFY(center != layout.end());
        QCOMPARE(center->sprite, QStringLiteral("peony"));
    }

    void stemsPointToBinding()
    {
        // цветок слева от середины наклонён влево (стебель уходит вправо вниз, к связке), справа — наоборот
        for (const fb::Placed& p : fb::bouquetLayout({ { "roseRed", 15 } }, {}, "mix")) {
            if (p.x < fb::kBindX - 5)
                QVERIFY(p.rotation < 0);
            if (p.x > fb::kBindX + 5)
                QVERIFY(p.rotation > 0);
        }
    }

    void everyProductHasPicture()
    {
        for (const fb::Product& p : fb::products())
            QVERIFY2(!fb::productPreview(p).value("layout").toList().isEmpty(), qPrintable(p.name));
    }

    void builderSettingsFromServer()
    {
        const fb::BuilderSettings s = fb::builderSettingsFromJson(QJsonDocument::fromJson(R"({
            "flowers": [ { "id": "custom_1", "custom": true, "name": "Пион", "price": 15, "enabled": true },
                         { "id": "custom_2", "custom": true, "name": "Эвкалипт", "green": true, "enabled": false },
                         { "id": "peony", "price": 12, "enabled": true } ],
            "packs": { "paper": true, "basket": false, "box": false },
            "colors": [ false, true, false, false, false, false, false, false ] })").object());
        // встроенный цветок прошлой версии пропущен, снятый с продажи остаётся у флориста
        QCOMPARE(s.flowers.size(), 1);
        QCOMPARE(s.flowers[0].price, 15);
        QCOMPARE(s.custom.size(), 2);
        QVERIFY(s.custom[1].green);
        QCOMPARE(s.packs, QStringList { "paper" });
        QVERIFY(!s.colorEnabled(0) && s.colorEnabled(1));
        // флорист снял всё — упаковка и цвета остаются по умолчанию, а не пропадают
        const fb::BuilderSettings empty = fb::builderSettingsFromJson(QJsonDocument::fromJson(
            R"({ "packs": { "paper": false, "basket": false, "box": false }, "colors": [ false, false, false, false, false, false, false, false ] })").object());
        QCOMPARE(empty.packs.size(), 3);
        QVERIFY(empty.colorEnabled(0));
    }

    void greensUpToThree()
    {
        const auto layout = fb::bouquetLayout({}, { { "euca", 5 } }, "mix");
        QCOMPARE(std::count_if(layout.begin(), layout.end(), [](const fb::Placed& p) { return p.sprite == "euca"; }), 3);
    }

    // ---------- мозаика: букет сверху ----------
    void mosaicShowsEveryStem()
    {
        const auto dots = fb::mosaicLayout({ { "custom_1", 7 }, { "custom_2", 5 } }, { { "custom_3", 2 } }, "mix");
        const auto flowers = std::count_if(dots.begin(), dots.end(), [](const fb::Dot& d) { return !d.green; });
        QCOMPARE(flowers, 12);
        QCOMPARE(dots.size(), 14);
        QVERIFY(dots[0].green && dots[1].green);   // зелень рисуется первой, под цветами
        // точки цветов в круге и не налезают друг на друга
        for (const fb::Dot& d : dots)
            QVERIFY(std::hypot(d.x - 100, d.y - 100) + d.r <= 100);
        for (int i = 2; i < dots.size(); ++i)
            for (int j = i + 1; j < dots.size(); ++j)
                QVERIFY(std::hypot(dots[i].x - dots[j].x, dots[i].y - dots[j].y) >= dots[i].r * 1.8);
    }

    void mosaicCapsAtMax()
    {
        const auto dots = fb::mosaicLayout({ { "custom_1", 51 }, { "custom_2", 51 }, { "custom_3", 1 } }, {}, "mix");
        QCOMPARE(dots.size(), fb::kMosaicMax);
        // редкий вид всё равно виден
        QVERIFY(std::any_of(dots.begin(), dots.end(), [](const fb::Dot& d) { return d.sprite == "custom_3"; }));
    }

    void mosaicArrangements()
    {
        const QList<fb::StemGroup> two { { "custom_1", 5 }, { "custom_2", 10 } };
        const auto center = fb::mosaicLayout(two, {}, "center");
        const auto mid = std::find_if(center.begin(), center.end(), [](const fb::Dot& d) { return d.x == 100 && d.y == 100; });
        QCOMPARE(mid->sprite, QStringLiteral("custom_1"));
        // «по сторонам»: все точки первого вида левее точек второго
        const auto edge = [](const QList<fb::Dot>& dots, bool byX) {
            double first = 0, second = 200;
            for (const fb::Dot& d : dots) {
                const double v = byX ? d.x : d.y;
                if (d.sprite == QLatin1String("custom_1"))
                    first = std::max(first, v);
                else
                    second = std::min(second, v);
            }
            return first <= second + 0.01;
        };
        QVERIFY(edge(fb::mosaicLayout(two, {}, "sides"), true));
        // «полосами»: первый вид сверху
        QVERIFY(edge(fb::mosaicLayout(two, {}, "rows"), false));
        QVERIFY(fb::mosaicLayout({ { "custom_1", 0 } }, {}, "mix").isEmpty());
    }

    void dotColorFallback()
    {
        fb::FlowerKind k { "custom_9", "Мак", 5, false, "мак", "мака", "маков", true };
        QVERIFY(QRegularExpression("^#[0-9a-f]{6}$").match(fb::dotColor(k)).hasMatch());
        QCOMPARE(fb::dotColor(k), fb::dotColor(k));   // постоянный, не случайный
        k.color = "#123456";
        QCOMPARE(fb::dotColor(k), QStringLiteral("#123456"));
    }

    // ---------- цены заказа: их пересчитывает сервер ----------
    void bouquetPriceByShopRules()
    {
        fb::BuilderSettings s = fb::defaultBuilderSettings();
        s.flowers = { { "custom_1", "Роза", 6, false, "роза", "розы", "роз", true },
                      { "custom_2", "Эвкалипт", 3, true, "эвкалипт", "эвкалипт", "эвкалипт", true } };
        fb::BouquetRecipe r { { { "custom_1", 7 }, { "custom_2", 2 } }, "paper", 2, -1, 0 };
        QCOMPARE(fb::bouquetPrice(s, r), 7 * 6 + 2 * 3 + 2 * fb::kSheetPrice);
        // рецепт переживает дорогу до сервера и обратно
        QCOMPARE(fb::bouquetPrice(s, fb::recipeFromJson(fb::recipeToJson(r))), fb::bouquetPrice(s, r));

        r.sheets = 1;                                  // листов меньше минимума
        QCOMPARE(fb::bouquetPrice(s, r), -1);
        r.sheets = 2;
        r.flowers[0].count = 500;                      // подделанное количество
        QCOMPARE(fb::bouquetPrice(s, r), -1);
        r.flowers[0] = { "custom_9", 3 };              // цветка нет в продаже
        QCOMPARE(fb::bouquetPrice(s, r), -1);
        r.flowers = { { "custom_1", 3 } };
        r.pack = "box";
        r.box = -1;                                    // коробка не выбрана
        QCOMPARE(fb::bouquetPrice(s, r), -1);
        r.box = 0;
        QCOMPARE(fb::bouquetPrice(s, r), 3 * 6 + fb::boxSizes()[0].price);
        s.packs.removeAll("box");                      // флорист снял коробки с продажи
        QCOMPARE(fb::bouquetPrice(s, r), -1);
    }

    void productPriceBySizeAndExtras()
    {
        const fb::Product& p = *fb::findProduct(0);    // 129 BYN
        QCOMPARE(fb::productPrice(p, "M", {}), 129);
        QCOMPARE(fb::productPrice(p, "L", { "card", "vase" }), fb::sizeOptions(p)[2].price + 5 + 15);
        QCOMPARE(fb::productPrice(p, "XXL", {}), -1);
        QCOMPARE(fb::productPrice(p, "M", { "gold" }), -1);
        QCOMPARE(fb::productPrice(p, "M", { "card", "card" }), -1);   // одно дополнение дважды
    }

    void anyGreenIsDrawn()
    {
        // зелень флориста (custom_N) тоже видна, у двух видов — разные места
        const auto layout = fb::bouquetLayout({}, { { "custom_3", 2 }, { "custom_4", 1 } }, "mix");
        QCOMPARE(layout.size(), 3);
        QVERIFY(layout[0].x != layout[2].x || layout[0].y != layout[2].y);
    }

    // ---------- проверка ввода ----------
    void validPhone_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("normalized");
        QTest::newRow("с пробелами") << "+375 29 123-45-67" << "+375291234567";
        QTest::newRow("через 80") << "80 (44) 765 43 21" << "+375447654321";
        QTest::newRow("без кода страны") << "33 111 22 33" << "+375331112233";
        QTest::newRow("мало цифр") << "+375 29 123" << "";
        QTest::newRow("лишние цифры") << "+375 29 123 45 678" << "";
        QTest::newRow("чужой оператор") << "+375 17 123 45 67" << "";
        QTest::newRow("буквы") << "телефон" << "";
    }
    void validPhone()
    {
        QFETCH(QString, input);
        QFETCH(QString, normalized);
        QCOMPARE(fb::check::normalizedPhone(input), normalized);
        QCOMPARE(fb::check::phone(input).isEmpty(), !normalized.isEmpty());
    }

    void validNameAndPassword()
    {
        QVERIFY(fb::check::name(QStringLiteral("Анна-Мария")).isEmpty());
        QVERIFY(fb::check::name(QStringLiteral("Д'Артаньян")).isEmpty());
        QVERIFY(!fb::check::name(QStringLiteral("  ")).isEmpty());
        QVERIFY(!fb::check::name(QStringLiteral("А")).isEmpty());
        QVERIFY(!fb::check::name(QStringLiteral("Анна123")).isEmpty());
        QVERIFY(!fb::check::name(QString(41, QLatin1Char('a'))).isEmpty());

        QVERIFY(fb::check::password(QStringLiteral("roza2026")).isEmpty());
        QVERIFY(!fb::check::password(QStringLiteral("ab1")).isEmpty());          // короткий
        QVERIFY(!fb::check::password(QStringLiteral("abcdefgh")).isEmpty());     // без цифр
        QVERIFY(!fb::check::password(QStringLiteral("12345678")).isEmpty());     // без букв
        QVERIFY(!fb::check::password(QStringLiteral("roza 2026")).isEmpty());    // пробел
        QVERIFY(!fb::check::passwordRepeat(QStringLiteral("roza2026"), QStringLiteral("roza2025")).isEmpty());
    }

    void validDatesAndAddress()
    {
        const QDate today(2026, 11, 5);
        QVERIFY(fb::check::birthday(QString(), today).isEmpty());                 // необязательное поле
        QVERIFY(fb::check::birthday(QStringLiteral("29.02.2004"), today).isEmpty());
        QVERIFY(!fb::check::birthday(QStringLiteral("29.02.2005"), today).isEmpty());
        QVERIFY(!fb::check::birthday(QStringLiteral("01.01.2030"), today).isEmpty());
        QVERIFY(!fb::check::birthday(QStringLiteral("1.1.2000"), today).isEmpty());
        QVERIFY(!fb::check::birthday(QStringLiteral("01.01.1890"), today).isEmpty());

        QVERIFY(fb::check::dayOfMonth(QStringLiteral("29"), 2).isEmpty());
        QVERIFY(!fb::check::dayOfMonth(QStringLiteral("30"), 2).isEmpty());
        QVERIFY(!fb::check::dayOfMonth(QStringLiteral("31"), 4).isEmpty());
        QVERIFY(!fb::check::dayOfMonth(QStringLiteral("пять"), 1).isEmpty());

        QVERIFY(fb::check::address(QStringLiteral("ул. Лесная, 7, кв. 12")).isEmpty());
        QVERIFY(!fb::check::address(QStringLiteral("ул. Лесная")).isEmpty());     // нет номера дома
        QVERIFY(!fb::check::address(QStringLiteral("7")).isEmpty());
    }

    void validOtherFields()
    {
        QVERIFY(fb::check::email(QString()).isEmpty());
        QVERIFY(fb::check::email(QStringLiteral("anna@mail.by")).isEmpty());
        QVERIFY(!fb::check::email(QStringLiteral("anna@mail")).isEmpty());
        QVERIFY(!fb::check::email(QStringLiteral("anna..b@mail.by")).isEmpty());

        QVERIFY(fb::check::serverUrl(QStringLiteral("192.168.1.10:8080")).isEmpty());
        QVERIFY(!fb::check::serverUrl(QStringLiteral("ftp://shop")).isEmpty());
        QVERIFY(!fb::check::serverUrl(QStringLiteral("http://")).isEmpty());

        QVERIFY(fb::check::price(QStringLiteral(" 45 ")).isEmpty());
        QVERIFY(!fb::check::price(QStringLiteral("0")).isEmpty());
        QVERIFY(!fb::check::price(QStringLiteral("4.5")).isEmpty());
        QVERIFY(!fb::check::price(QStringLiteral("10000")).isEmpty());

        QVERIFY(fb::check::code(QStringLiteral("0427")).isEmpty());
        QVERIFY(!fb::check::code(QStringLiteral("427")).isEmpty());
        QVERIFY(!fb::check::code(QStringLiteral("04a7")).isEmpty());

        QVERIFY(fb::check::promo(QStringLiteral("FLOWER10")).isEmpty());
        QVERIFY(!fb::check::promo(QStringLiteral("FREE100")).isEmpty());
        QVERIFY(!fb::check::review(QStringLiteral("ок")).isEmpty());
        QVERIFY(!fb::check::title(QStringLiteral("   ")).isEmpty());
        QVERIFY(!fb::check::optional(QString(201, QLatin1Char('a')), 200).isEmpty());
    }

    // Интервалы доставки: двухчасовые, в часы работы; сегодня — только те, к которым букет успеют собрать
    void deliverySlots()
    {
        fb::ShopInfo shop;   // 9–21, сборка 90 минут
        const QDate day(2026, 11, 16);
        const auto at = [&](int h, int m) { return fb::deliverySlots(shop, QDateTime(day, QTime(h, m))); };

        // рано утром доступен весь день: 6 интервалов сегодня и 6 завтра
        QCOMPARE(at(6, 0).size(), 12);
        QCOMPARE(at(6, 0).first(), QStringLiteral("Сегодня 9–11"));
        QCOMPARE(at(6, 0).last(), QStringLiteral("Завтра 19–21"));
        // в 15:40 букет будет готов к 17:10 — ближайший интервал начинается в 19
        QCOMPARE(at(15, 40).first(), QStringLiteral("Сегодня 19–21"));
        // в 17:30 — ровно к 19:00, интервал ещё доступен; минутой позже — уже нет
        QCOMPARE(at(17, 30).first(), QStringLiteral("Сегодня 19–21"));
        QCOMPARE(at(17, 31).first(), QStringLiteral("Завтра 9–11"));
        QCOMPARE(at(23, 0).size(), 6);

        // нечётное число часов: неполный интервал в конце дня не предлагается
        shop.openHour = 10;
        shop.closeHour = 15;
        QCOMPARE(at(23, 0), (QStringList { QStringLiteral("Завтра 10–12"), QStringLiteral("Завтра 12–14") }));
        QCOMPARE(fb::workingHours(shop), QStringLiteral("10:00–15:00"));
    }

    void shopInfoRules()
    {
        fb::ShopInfo shop;
        QVERIFY(fb::checkShopInfo(shop).isEmpty());
        shop.phone = QStringLiteral("+375 17 123-45-67");   // городской номер тоже годится
        QVERIFY(fb::checkShopInfo(shop).isEmpty());
        shop.phone = QStringLiteral("123");
        QVERIFY(!fb::checkShopInfo(shop).isEmpty());
        shop.phone.clear();
        shop.closeHour = shop.openHour + 1;                 // меньше одного интервала
        QVERIFY(!fb::checkShopInfo(shop).isEmpty());
        shop.closeHour = 21;
        shop.deliveryMinutes = 0;
        QVERIFY(!fb::checkShopInfo(shop).isEmpty());
        shop.deliveryMinutes = 25;
        shop.name.clear();
        QVERIFY(!fb::checkShopInfo(shop).isEmpty());

        // настройки переживают запись в файл, испорченные — заменяются обычными
        fb::ShopInfo saved;
        saved.name = QStringLiteral("Флора");
        saved.openHour = 8;
        QCOMPARE(fb::shopInfoFromJson(saved.toJson()).name, QStringLiteral("Флора"));
        QCOMPARE(fb::shopInfoFromJson(saved.toJson()).openHour, 8);
        QCOMPARE(fb::shopInfoFromJson({ { "openHour", 30 }, { "closeHour", 2 } }).openHour, 9);
    }
};

QTEST_APPLESS_MAIN(TestShop)
#include "tst_shop.moc"
