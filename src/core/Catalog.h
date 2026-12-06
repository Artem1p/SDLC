#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include "core/BouquetLayout.h"

// Каталог готовых букетов, поиск и фильтры (REQ-FUNC-003, REQ-FUNC-004) и расчёт корзины (REQ-FUNC-008).
// Букеты приходят с сервера магазина.
namespace fb {

struct Product {
    int id;
    QString name;
    int price;
    int oldPrice;            // 0 — без скидки
    QStringList categories;  // rose, peony, tulip, gerbera, mix, box, basket
    QString tag;             // hit, new, sale или пусто
    bool today;              // можно доставить сегодня
    double rating;
    int reviews;
    int popularity;
    QString details;         // состав для карточки и корзины
    QString bgFrom;          // фон картинки в карточке
    QString bgTo;
    QStringList occasions;   // bday, march, date, sorry, wed
    QStringList composition; // «Пионы × 7» — для карточки букета
    // из чего собрана картинка букета: те же цветы и упаковка, что в конструкторе
    QList<StemGroup> heads;
    QList<StemGroup> greens;
    QString pack;            // paper, basket, box
    int packColor = 0;       // индекс в fb::packColors()
    bool home = true;        // показывать в «Хитах продаж» на главной
    QString photo;           // файл настоящего фото букета («product_3_1.jpg») или пусто — тогда букет рисуется из цветов
};

// Где лежат фото букетов (адрес папки с / на конце): у приложения и у сервера папки разные
void setPhotoLocation(const QString& folderUrl);
// Адрес фото или пустая строка, если файла ещё нет (не скачан)
QString photoUrl(const QString& file);

// Картинка готового букета (для QML) — та же раскладка, что у букета из конструктора
QVariantMap productPreview(const Product& p);
// Букет собран из цветов флориста (custom_N). Примерные букеты прошлых версий из встроенных цветов — нет,
// их убирают и сервер, и приложение.
bool isShopBouquet(const Product& p);

// Текущий каталог — букеты, которые флорист выставил на сервере (сначала пусто)
const QList<Product>& products();
void setProducts(const QList<Product>& list);
const Product* findProduct(int id);
// Букет в JSON и обратно — так каталог передаётся между сервером и приложением
Product productFromJson(const QJsonObject& o);
QJsonObject productToJson(const Product& p);

// Индексы букетов, подходящих под фильтр, в нужном порядке.
// category — all или категория; occasion — повод или пусто; sort — pop, cheap, exp, rate
QList<int> filterProducts(const QList<Product>& all, const QString& category, const QString& occasion,
                          const QString& search, int maxPrice, bool todayOnly, const QString& sort);

// Размеры букета в карточке (REQ-FUNC-003): M — как на фото, S дешевле, L больше
struct SizeOption {
    QString id;
    QString note;
    int price;
};
QList<SizeOption> sizeOptions(const Product& p);

// Дополнения к букету
struct Extra {
    QString id;
    QString name;
    int price;
};
const QList<Extra>& extras();

inline constexpr int kFreeDeliveryFrom = 100;   // BYN, с этой суммы товаров доставка бесплатная
inline constexpr int kDeliveryPrice = 10;

// Скидка по промокоду в процентах; 0 — код не подходит
int promoPercent(const QString& code);

// Суммы в копейках: скидка в процентах не округляется до целых рублей
struct CartTotals {
    int goods = 0;            // BYN
    int discountCents = 0;
    int delivery = 0;         // BYN
    int totalCents = 0;
    int toFreeDelivery = 0;   // сколько ещё добрать до бесплатной доставки, BYN
};

// Бесплатную доставку даёт сумма товаров до скидки — промокод не делает доставку платной
CartTotals cartTotals(int goods, int percent);

}  // namespace fb
