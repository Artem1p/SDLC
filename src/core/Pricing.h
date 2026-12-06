#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include "core/Catalog.h"
#include "core/Flowers.h"

// Цены заказа. Их считает и приложение (чтобы показать сумму), и сервер (чтобы её проверить):
// сумма, присланная телефоном, на веру не принимается.
namespace fb {

// Букет из конструктора: что в нём и во что упакован
struct BouquetRecipe {
    QList<StemGroup> flowers;   // id цветка и количество
    QString pack;               // paper, basket, box
    int sheets = 0;             // листов бумаги (для paper)
    int box = -1;               // индекс в fb::boxSizes() (для box)
    int color = 0;              // индекс в fb::packColors()
};

QJsonObject recipeToJson(const BouquetRecipe& r);
BouquetRecipe recipeFromJson(const QJsonObject& o);

// Цена букета из конструктора по настройкам магазина. -1 — такой букет сейчас собрать нельзя:
// цветок, упаковку или цвет сняли с продажи, листов меньше минимума, букет не влезает в коробку.
int bouquetPrice(const BuilderSettings& settings, const BouquetRecipe& r);

// Цена готового букета: размер S, M или L и дополнения (id из fb::extras()). -1 — нет такого размера или дополнения.
int productPrice(const Product& p, const QString& size, const QStringList& extraIds);

inline constexpr int kMaxQuantity = 20;      // одинаковых букетов в заказе
inline constexpr int kMaxPerFlower = 51;     // стеблей одного вида
inline constexpr int kMaxSheets = 12;

}  // namespace fb
