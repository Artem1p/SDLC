#include "core/Catalog.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QUrl>
#include <QtMath>

#include <algorithm>

#include "core/Flowers.h"

namespace fb {

namespace {

// Каталог пуст, пока флорист не добавит букеты в панели сервера
QList<Product>& storage()
{
    static QList<Product> list;
    return list;
}

QString& photoFolder()
{
    static QString folder;
    return folder;
}

QStringList stringList(const QJsonValue& v)
{
    QStringList out;
    for (const QJsonValue& x : v.toArray())
        out << x.toString();
    return out;
}

}  // namespace

const QList<Product>& products()
{
    return storage();
}

void setProducts(const QList<Product>& list)
{
    storage() = list;
}

// «из чего собран» в JSON: [{"sprite": "peony", "count": 5}, …]
QList<StemGroup> groupsFromJson(const QJsonValue& v)
{
    QList<StemGroup> out;
    for (const QJsonValue& x : v.toArray())
        out << StemGroup { x.toObject().value("sprite").toString(), x.toObject().value("count").toInt() };
    return out;
}

QJsonArray groupsToJson(const QList<StemGroup>& groups)
{
    QJsonArray out;
    for (const StemGroup& g : groups)
        out << QJsonObject { { "sprite", g.sprite }, { "count", g.count } };
    return out;
}

Product productFromJson(const QJsonObject& o)
{
    const QJsonObject b = o.value("bouquet").toObject();
    return { o.value("id").toInt(), o.value("name").toString(), o.value("price").toInt(), o.value("oldPrice").toInt(),
             stringList(o.value("categories")), o.value("tag").toString(), o.value("today").toBool(),
             o.value("rating").toDouble(), o.value("reviews").toInt(), o.value("popularity").toInt(),
             o.value("details").toString(), o.value("bgFrom").toString(QStringLiteral("#fff1f5")),
             o.value("bgTo").toString(QStringLiteral("#ffdbe6")), stringList(o.value("occasions")),
             stringList(o.value("composition")), groupsFromJson(b.value("heads")), groupsFromJson(b.value("greens")),
             b.value("pack").toString(QStringLiteral("paper")), b.value("color").toInt(), o.value("home").toBool(true),
             o.value("photo").toString() };
}

QJsonObject productToJson(const Product& p)
{
    return { { "id", p.id }, { "name", p.name }, { "price", p.price }, { "oldPrice", p.oldPrice },
             { "categories", QJsonArray::fromStringList(p.categories) }, { "tag", p.tag }, { "today", p.today },
             { "rating", p.rating }, { "reviews", p.reviews }, { "popularity", p.popularity }, { "details", p.details },
             { "bgFrom", p.bgFrom }, { "bgTo", p.bgTo }, { "occasions", QJsonArray::fromStringList(p.occasions) },
             { "composition", QJsonArray::fromStringList(p.composition) },
             { "bouquet", QJsonObject { { "heads", groupsToJson(p.heads) }, { "greens", groupsToJson(p.greens) },
                                        { "pack", p.pack }, { "color", p.packColor } } },
             { "home", p.home }, { "photo", p.photo } };
}

QVariantMap productPreview(const Product& p)
{
    QVariantMap spec = previewSpec(p.heads, p.greens, QStringLiteral("mix"), p.pack, p.packColor, 0);
    // настоящее фото букета важнее рисунка из цветов
    const QString photo = photoUrl(p.photo);
    if (!photo.isEmpty())
        spec.insert("photo", photo);
    return spec;
}

void setPhotoLocation(const QString& folderUrl)
{
    photoFolder() = folderUrl;
}

QString photoUrl(const QString& file)
{
    if (file.isEmpty() || photoFolder().isEmpty())
        return {};
    const QString url = photoFolder() + file;
    return QFile::exists(QUrl(url).toLocalFile()) ? url : QString();
}

bool isShopBouquet(const Product& p)
{
    const auto shop = [](const StemGroup& g) { return isCustomFlower(g.sprite); };
    return (!p.heads.isEmpty() || !p.photo.isEmpty()) && std::all_of(p.heads.begin(), p.heads.end(), shop)
           && std::all_of(p.greens.begin(), p.greens.end(), shop);
}

const Product* findProduct(int id)
{
    for (const Product& p : products())
        if (p.id == id)
            return &p;
    return nullptr;
}

QList<int> filterProducts(const QList<Product>& all, const QString& category, const QString& occasion,
                          const QString& search, int maxPrice, bool todayOnly, const QString& sort)
{
    // по словам категории тоже ищем: «пион» находит все букеты с пионами
    static const QHash<QString, QString> words {
        { "rose", QStringLiteral("роза розы") }, { "peony", QStringLiteral("пион пионы") },
        { "tulip", QStringLiteral("тюльпан тюльпаны") }, { "gerbera", QStringLiteral("гербера герберы") },
        { "mix", QStringLiteral("микс") }, { "box", QStringLiteral("коробка") }, { "basket", QStringLiteral("корзина") },
    };
    const QString q = search.trimmed().toLower();

    QList<int> out;
    for (int i = 0; i < all.size(); ++i) {
        const Product& p = all[i];
        if (category != QLatin1String("all") && !p.categories.contains(category))
            continue;
        if (!occasion.isEmpty() && !p.occasions.contains(occasion))
            continue;
        if (p.price > maxPrice || (todayOnly && !p.today))
            continue;
        if (!q.isEmpty()) {
            QString text = p.name + ' ' + p.details;
            for (const QString& c : p.categories)
                text += ' ' + words.value(c);
            if (!text.toLower().contains(q))
                continue;
        }
        out << i;
    }

    const auto by = [&](auto key) {
        std::stable_sort(out.begin(), out.end(), [&](int a, int b) { return key(all[a]) < key(all[b]); });
    };
    if (sort == QLatin1String("cheap"))
        by([](const Product& p) { return p.price; });
    else if (sort == QLatin1String("exp"))
        by([](const Product& p) { return -p.price; });
    else if (sort == QLatin1String("rate"))
        by([](const Product& p) { return -p.rating; });
    else
        by([](const Product& p) { return -p.popularity; });
    return out;
}

QList<SizeOption> sizeOptions(const Product& p)
{
    return { { QStringLiteral("S"), QStringLiteral("поменьше"), qRound(p.price * 0.75) },
             { QStringLiteral("M"), QStringLiteral("как на фото"), p.price },
             { QStringLiteral("L"), QStringLiteral("побольше"), qRound(p.price * 1.4) } };
}

const QList<Extra>& extras()
{
    static const QList<Extra> list {
        { QStringLiteral("card"), QStringLiteral("Открытка"), 5 },
        { QStringLiteral("vase"), QStringLiteral("Ваза"), 15 },
        { QStringLiteral("sweets"), QStringLiteral("Конфеты"), 12 },
    };
    return list;
}

int promoPercent(const QString& code)
{
    return code.trimmed().compare(QLatin1String("FLOWER10"), Qt::CaseInsensitive) == 0 ? 10 : 0;
}

CartTotals cartTotals(int goods, int percent)
{
    CartTotals t;
    t.goods = goods;
    t.discountCents = goods * percent;   // goods × 100 копеек × percent / 100
    if (goods > 0 && goods < kFreeDeliveryFrom) {
        t.delivery = kDeliveryPrice;
        t.toFreeDelivery = kFreeDeliveryFrom - goods;
    }
    t.totalCents = goods * 100 - t.discountCents + t.delivery * 100;
    return t;
}

}  // namespace fb
