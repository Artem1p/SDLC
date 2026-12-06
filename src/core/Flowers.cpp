#include "core/Flowers.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QUrl>
#include <QRegularExpression>

#include <algorithm>

#include "core/Packaging.h"

namespace fb {

namespace {

struct SpriteLocations {
    QString builtin = QStringLiteral("qrc:/qt/qml/FlowerBox/resources/flowers/");
    QString custom;
    QString packs = QStringLiteral("qrc:/qt/qml/FlowerBox/resources/pack/");
};

SpriteLocations& locations()
{
    static SpriteLocations l;
    return l;
}

}  // namespace

bool isCustomFlower(const QString& id)
{
    return id.startsWith(QLatin1String("custom_"));
}

QString dotColor(const FlowerKind& k)
{
    if (!k.color.isEmpty())
        return k.color;
    static const QStringList flowers { "#d6334f", "#f28cb1", "#f5ede6", "#f4a03a", "#c879d8", "#f7d548", "#e8607a" };
    static const QStringList greens { "#6f9e72", "#9cbf8f", "#4f7d5c" };
    const QStringList& palette = k.green ? greens : flowers;
    return palette[int(qHash(k.id) % uint(palette.size()))];
}

void setSpriteLocations(const QString& builtinFlowers, const QString& customFlowers, const QString& packs)
{
    locations() = { builtinFlowers, customFlowers, packs };
}

QString spriteUrl(const QString& id)
{
    return (isCustomFlower(id) ? locations().custom : locations().builtin) + id + QStringLiteral(".png");
}

QString thumbUrl(const QString& id)
{
    const QString url = locations().custom + id + QStringLiteral("_t.jpg");
    return isCustomFlower(id) && QFile::exists(QUrl(url).toLocalFile()) ? url : spriteUrl(id);
}

QString packBase()
{
    return locations().packs;
}

const FlowerKind* BuilderSettings::kind(const QString& id) const
{
    for (const QList<FlowerKind>* list : { &flowers, &custom })
        for (const FlowerKind& k : *list)
            if (k.id == id)
                return &k;
    return nullptr;
}

BuilderSettings defaultBuilderSettings()
{
    // цветов нет, пока флорист не добавит их в панели
    BuilderSettings s;
    for (int i = 0; i < packColors().size(); ++i)
        s.colors << true;
    return s;
}

QJsonObject BuilderSettings::toJson() const
{
    QJsonArray list;
    const auto entry = [&](const FlowerKind& k) {
        const auto it = std::find_if(flowers.begin(), flowers.end(), [&](const FlowerKind& f) { return f.id == k.id; });
        return QJsonObject { { "id", k.id }, { "name", k.name }, { "green", k.green }, { "custom", k.custom }, { "color", k.color },
                             { "price", it == flowers.end() ? k.price : it->price }, { "enabled", it != flowers.end() } };
    };
    for (const FlowerKind& k : custom)
        list << entry(k);
    QJsonObject p;
    for (const QString& id : kAllPacks)
        p.insert(id, packs.contains(id));
    QJsonArray c;
    for (bool on : colors)
        c << on;
    return { { "flowers", list }, { "packs", p }, { "colors", c } };
}

BuilderSettings builderSettingsFromJson(const QJsonObject& o)
{
    const BuilderSettings def = defaultBuilderSettings();
    BuilderSettings s;
    const QJsonArray list = o.value("flowers").toArray();
    // цветы флориста в порядке добавления; встроенные цветы прошлых версий пропускаются
    for (const QJsonValue& v : list) {
        const QJsonObject f = v.toObject();
        const QString id = f.value("id").toString();
        if (!f.value("custom").toBool() || !isCustomFlower(id))
            continue;
        const QString name = f.value("name").toString().trimmed();
        const QString lower = name.toLower();
        static const QRegularExpression hex(QStringLiteral("^#[0-9a-fA-F]{6}$"));
        const QString color = f.value("color").toString();
        const FlowerKind k { id, name, std::max(1, f.value("price").toInt(1)), f.value("green").toBool(), lower, lower, lower, true,
                             hex.match(color).hasMatch() ? color : QString() };
        s.custom << k;
        if (f.value("enabled").toBool(true))
            s.flowers << k;
    }
    s.packs.clear();
    const QJsonObject p = o.value("packs").toObject();
    for (const QString& id : kAllPacks)
        if (p.isEmpty() || p.value(id).toBool(true))
            s.packs << id;
    if (s.packs.isEmpty())
        s.packs = def.packs;
    const QJsonArray c = o.value("colors").toArray();
    for (int i = 0; i < packColors().size(); ++i)
        s.colors << (c.isEmpty() || c.at(i).toBool(true));
    if (!s.colors.contains(true))
        s.colors = def.colors;
    return s;
}

}  // namespace fb
