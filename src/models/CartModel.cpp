#include "models/CartModel.h"

#include <QJsonArray>

#include <algorithm>

#include "models/BouquetBuilder.h"
#include "models/Shop.h"

CartModel::CartModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int CartModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant CartModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Item& it = m_items[index.row()];
    switch (role) {
    case TitleRole: return it.title;
    case DetailsRole: return it.details;
    case PriceRole: return it.price;
    case QuantityRole: return it.quantity;
    case CustomRole: return it.productId < 0;
    case PreviewRole: return it.preview;
    case BgFromRole: return it.bgFrom;
    case BgToRole: return it.bgTo;
    case ProductIdRole: return it.productId;
    }
    return {};
}

QHash<int, QByteArray> CartModel::roleNames() const
{
    return { { TitleRole, "title" }, { DetailsRole, "details" }, { PriceRole, "price" }, { QuantityRole, "quantity" },
             { CustomRole, "custom" }, { PreviewRole, "preview" },
             { BgFromRole, "bgFrom" }, { BgToRole, "bgTo" }, { ProductIdRole, "productId" } };
}

int CartModel::count() const
{
    int n = 0;
    for (const Item& it : m_items)
        n += it.quantity;
    return n;
}

fb::CartTotals CartModel::totals() const
{
    int sum = 0;
    for (const Item& it : m_items)
        sum += it.price * it.quantity;
    return fb::cartTotals(sum, fb::promoPercent(m_promo));
}

void CartModel::append(const Item& item)
{
    beginInsertRows({}, int(m_items.size()), int(m_items.size()));
    m_items << item;
    endInsertRows();
    emit changed();
}

void CartModel::addProduct(const fb::Product& p, int sizeIndex, const QStringList& extraIds, int quantity)
{
    const QList<fb::SizeOption> sizes = fb::sizeOptions(p);
    const fb::SizeOption& size = sizes.value(std::clamp(sizeIndex, 0, int(sizes.size()) - 1));

    // тот же букет того же размера с теми же дополнениями — увеличиваем количество
    for (int r = 0; r < m_items.size(); ++r) {
        const Item& it = m_items[r];
        if (it.productId == p.id && it.size == size.id && it.extras == extraIds) {
            change(r, quantity);
            return;
        }
    }

    int price = size.price;
    QStringList extraNames;
    for (const fb::Extra& e : fb::extras()) {
        if (extraIds.contains(e.id)) {
            price += e.price;
            extraNames << e.name.toLower();
        }
    }
    QString details = size.id == QLatin1String("M") ? p.details : tr("Размер %1 · %2").arg(size.id, size.note);
    if (!extraNames.isEmpty())
        details += '\n' + QStringLiteral("+ ") + extraNames.join(QStringLiteral(", "));

    Item item { p.id, size.id, extraIds, p.name, details, price, std::clamp(quantity, 1, kMaxQuantity), fb::productPreview(p), p.bgFrom, p.bgTo };
    append(item);
}

void CartModel::addBouquet(BouquetBuilder* builder)
{
    if (!builder || builder->stems() == 0)
        return;
    if (builder->generatedPhoto().isEmpty())
        builder->generatePhoto();
    append({ -1, {}, {}, tr("Мой букет"), builder->summary() + '\n' + builder->packSummary(), builder->total(), 1,
             builder->preview(), QStringLiteral("#f6f0ff"), QStringLiteral("#ffe6ee"),
             fb::recipeToJson(builder->recipe()).toVariantMap() });
}

QJsonObject CartModel::orderItem(int row) const
{
    const Item& it = m_items.value(row);
    QJsonObject o { { "title", it.title }, { "details", it.details }, { "price", it.price },
                    { "quantity", it.quantity }, { "productId", it.productId } };
    if (it.productId >= 0) {
        o.insert("size", it.size);
        o.insert("extras", QJsonArray::fromStringList(it.extras));
    } else {
        o.insert("bouquet", QJsonObject::fromVariantMap(it.recipe));
    }
    return o;
}

bool CartModel::reprice(const fb::BuilderSettings& settings)
{
    bool changed = false;
    QList<Item> kept;
    for (Item it : m_items) {
        int price = -1;
        if (it.productId >= 0) {
            if (const fb::Product* p = fb::findProduct(it.productId))
                price = fb::productPrice(*p, it.size, it.extras);
        } else {
            price = fb::bouquetPrice(settings, fb::recipeFromJson(QJsonObject::fromVariantMap(it.recipe)));
        }
        // букет сняли с продажи или его больше не собрать из того, что есть в магазине
        if (price < 0) {
            changed = true;
            continue;
        }
        changed |= price != it.price;
        it.price = price;
        kept << it;
    }
    if (!changed)
        return false;
    beginResetModel();
    m_items = kept;
    endResetModel();
    emit this->changed();
    return true;
}

void CartModel::change(int row, int delta)
{
    if (row < 0 || row >= m_items.size())
        return;
    const int next = std::clamp(m_items[row].quantity + delta, 1, kMaxQuantity);
    if (next == m_items[row].quantity)
        return;
    m_items[row].quantity = next;
    emit dataChanged(index(row), index(row), { QuantityRole });
    emit changed();
}

void CartModel::remove(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit changed();
}

void CartModel::clear()
{
    beginResetModel();
    m_items.clear();
    endResetModel();
    m_promo.clear();
    emit changed();
}

bool CartModel::applyPromo(const QString& code)
{
    if (fb::promoPercent(code) == 0)
        return false;
    m_promo = code.trimmed().toUpper();
    emit changed();
    return true;
}

QVariantMap CartModel::save() const
{
    QVariantList items;
    for (const Item& it : m_items)
        items << QVariantMap { { "productId", it.productId }, { "size", it.size }, { "extras", it.extras },
                               { "title", it.title }, { "details", it.details }, { "price", it.price },
                               { "quantity", it.quantity }, { "preview", it.preview },
                               { "bgFrom", it.bgFrom }, { "bgTo", it.bgTo }, { "recipe", it.recipe } };
    return { { "items", items }, { "promo", m_promo } };
}

int CartModel::addSaved(const QVariantMap& data, const fb::BuilderSettings& settings)
{
    int added = 0;
    for (const QVariant& v : data.value("items").toList()) {
        const QVariantMap m = v.toMap();
        Item it { m.value("productId").toInt(), m.value("size").toString(), m.value("extras").toStringList(),
                  m.value("title").toString(), m.value("details").toString(), 0,
                  std::clamp(m.value("quantity").toInt(), 1, kMaxQuantity), m.value("preview").toMap(),
                  m.value("bgFrom").toString(), m.value("bgTo").toString(), m.value("recipe").toMap() };
        if (it.productId >= 0) {
            const fb::Product* p = fb::findProduct(it.productId);
            if (!p)
                continue;   // букет больше не продаётся
            const QList<fb::SizeOption> sizes = fb::sizeOptions(*p);
            const auto size = std::find_if(sizes.begin(), sizes.end(), [&](const fb::SizeOption& s) { return s.id == it.size; });
            // через addProduct: название, фото и цена берутся сегодняшние, одинаковые строки складываются
            addProduct(*p, size == sizes.end() ? 1 : int(size - sizes.begin()), it.extras, it.quantity);
        } else {
            it.price = fb::bouquetPrice(settings, fb::recipeFromJson(QJsonObject::fromVariantMap(it.recipe)));
            if (it.price < 0)
                continue;   // такого цветка или упаковки в магазине уже нет
            append(it);
        }
        ++added;
    }
    return added;
}

void CartModel::restore(const QVariantMap& data)
{
    beginResetModel();
    m_items.clear();
    for (const QVariant& v : data.value("items").toList()) {
        const QVariantMap m = v.toMap();
        Item it { m.value("productId").toInt(), m.value("size").toString(), m.value("extras").toStringList(),
                  m.value("title").toString(), m.value("details").toString(), m.value("price").toInt(),
                  m.value("quantity").toInt(), m.value("preview").toMap(),
                  m.value("bgFrom").toString(), m.value("bgTo").toString(), m.value("recipe").toMap() };
        // букеты прошлой версии из встроенных цветов больше не продаются — убираем их из корзины
        const QVariantList layout = it.preview.value("layout").toList();
        const bool photo = !it.preview.value("photo").toString().isEmpty();
        if ((layout.isEmpty() && !photo) || std::any_of(layout.begin(), layout.end(), [](const QVariant& f) {
                return !fb::isCustomFlower(f.toMap().value("sprite").toString());
            }))
            continue;
        m_items << it;
    }
    m_promo = data.value("promo").toString();
    endResetModel();
    emit changed();
}
