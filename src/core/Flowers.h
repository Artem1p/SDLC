#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

// Цветы и упаковки конструктора. Какие из них продаются и по какой цене, решает флорист в панели сервера;
// он же может добавить свой цветок с фото (custom).
namespace fb {

struct FlowerKind {
    QString id;      // имя картинки «custom_N» — фото, которое флорист загрузил на сервер
    QString name;
    int price;       // BYN за стебель или ветку
    bool green;      // зелень и декор не считаются видом цветов
    QString one;     // «7 роз», «2 пиона» — для описания букета в корзине
    QString few;
    QString many;
    bool custom = false;
    QString color;   // цвет бутона «#rrggbb» — его считает сервер по фото; точка цветка в мозаике букета
};

// Цвет точки цветка в мозаике: с фото, а если его нет — постоянный цвет из палитры по id
QString dotColor(const FlowerKind& k);

bool isCustomFlower(const QString& id);

// Где лежат картинки цветов и упаковок: у приложения и у панели сервера пути разные
void setSpriteLocations(const QString& builtinFlowers, const QString& customFlowers, const QString& packs);
QString spriteUrl(const QString& id);
// Квадратное фото бутона для списка в «Собери сам» («custom_3_t.jpg»); пока его нет — вырезанный цветок
QString thumbUrl(const QString& id);
QString packBase();

inline const QStringList kAllPacks { QStringLiteral("paper"), QStringLiteral("basket"), QStringLiteral("box") };

// Настройки конструктора с сервера: цены, убранные цветы, свои цветы, доступные упаковки и цвета
struct BuilderSettings {
    QList<FlowerKind> flowers;   // в продаже, с ценами, в порядке показа
    QList<FlowerKind> custom;    // все свои цветы флориста, в том числе снятые с продажи
    QStringList packs = kAllPacks;
    QList<bool> colors;          // доступен ли цвет упаковки (по индексу fb::packColors())

    bool colorEnabled(int i) const { return i >= 0 && i < colors.size() && colors[i]; }
    // цветок по id (не важно, в продаже ли он)
    const FlowerKind* kind(const QString& id) const;
    QJsonObject toJson() const;
};

BuilderSettings defaultBuilderSettings();
// JSON вида {"flowers":[{"id","price","enabled","custom","name","green"}], "packs":{"paper":true,…}, "colors":[true,…]};
// берутся только цветы флориста (custom); если ни упаковки, ни цвета не осталось — берётся по умолчанию
BuilderSettings builderSettingsFromJson(const QJsonObject& o);

}  // namespace fb
