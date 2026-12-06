#include "core/Pricing.h"

#include <QJsonArray>

#include <algorithm>

#include "core/Packaging.h"

namespace fb {

QJsonObject recipeToJson(const BouquetRecipe& r)
{
    QJsonArray flowers;
    for (const StemGroup& g : r.flowers)
        if (g.count > 0)
            flowers << QJsonObject { { "sprite", g.sprite }, { "count", g.count } };
    return { { "flowers", flowers }, { "pack", r.pack }, { "sheets", r.sheets }, { "box", r.box }, { "color", r.color } };
}

BouquetRecipe recipeFromJson(const QJsonObject& o)
{
    BouquetRecipe r;
    for (const QJsonValue& v : o.value("flowers").toArray())
        r.flowers << StemGroup { v.toObject().value("sprite").toString(), v.toObject().value("count").toInt() };
    r.pack = o.value("pack").toString();
    r.sheets = o.value("sheets").toInt();
    r.box = o.value("box").toInt(-1);
    r.color = o.value("color").toInt();
    return r;
}

int bouquetPrice(const BuilderSettings& settings, const BouquetRecipe& r)
{
    int sum = 0;
    int stems = 0;
    QStringList seen;
    for (const StemGroup& g : r.flowers) {
        const auto kind = std::find_if(settings.flowers.begin(), settings.flowers.end(),
                                       [&](const FlowerKind& k) { return k.id == g.sprite; });
        if (kind == settings.flowers.end() || g.count < 1 || g.count > kMaxPerFlower || seen.contains(g.sprite))
            return -1;
        seen << g.sprite;
        sum += g.count * kind->price;
        stems += g.count;
    }
    if (stems == 0 || !settings.packs.contains(r.pack) || !settings.colorEnabled(r.color))
        return -1;

    if (r.pack == QLatin1String("paper")) {
        if (r.sheets < minSheets(stems) || r.sheets > kMaxSheets)
            return -1;
        return sum + r.sheets * kSheetPrice;
    }
    if (r.pack == QLatin1String("basket")) {
        const int i = smallestFitting(basketSizes(), stems);
        return i < 0 ? -1 : sum + basketSizes()[i].price;
    }
    if (r.box < 0 || r.box >= boxSizes().size() || boxSizes()[r.box].maxStems < stems)
        return -1;
    return sum + boxSizes()[r.box].price;
}

int productPrice(const Product& p, const QString& size, const QStringList& extraIds)
{
    int price = -1;
    for (const SizeOption& s : sizeOptions(p))
        if (s.id == size)
            price = s.price;
    if (price < 0)
        return -1;
    QStringList seen;
    for (const QString& id : extraIds) {
        const auto e = std::find_if(extras().begin(), extras().end(), [&](const Extra& x) { return x.id == id; });
        if (e == extras().end() || seen.contains(id))
            return -1;
        seen << id;
        price += e->price;
    }
    return price;
}

}  // namespace fb
