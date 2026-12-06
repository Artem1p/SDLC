#include "models/ProductListModel.h"

#include "core/Catalog.h"
#include "models/Shop.h"

ProductListModel::ProductListModel(Shop* shop, bool favoritesOnly, QObject* parent)
    : QAbstractListModel(parent)
    , m_shop(shop)
    , m_favoritesOnly(favoritesOnly)
{
    connect(m_shop, &Shop::favoritesChanged, this, &ProductListModel::onFavoritesChanged);
    refresh();
}

int ProductListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant ProductListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const fb::Product& p = fb::products()[m_rows[index.row()]];
    switch (role) {
    case IdRole: return p.id;
    case NameRole: return p.name;
    case PriceRole: return p.price;
    case OldPriceRole: return p.oldPrice;
    case PreviewRole: return fb::productPreview(p);
    case RatingRole: return p.rating;
    case ReviewsRole: return p.reviews;
    case TagRole: return p.tag;
    case TodayRole: return p.today;
    case FavoriteRole: return m_shop->isFavorite(p.id);
    case DetailsRole: return p.details;
    case BgFromRole: return p.bgFrom;
    case BgToRole: return p.bgTo;
    }
    return {};
}

QHash<int, QByteArray> ProductListModel::roleNames() const
{
    return { { IdRole, "productId" }, { NameRole, "name" }, { PriceRole, "price" }, { OldPriceRole, "oldPrice" },
             { PreviewRole, "preview" }, { RatingRole, "rating" }, { ReviewsRole, "reviews" }, { TagRole, "tag" },
             { TodayRole, "today" }, { FavoriteRole, "favorite" }, { DetailsRole, "details" },
             { BgFromRole, "bgFrom" }, { BgToRole, "bgTo" } };
}

void ProductListModel::setCategory(const QString& c)
{
    if (c == m_category)
        return;
    m_category = c;
    refresh();
}

void ProductListModel::setOccasion(const QString& o)
{
    if (o == m_occasion)
        return;
    m_occasion = o;
    refresh();
}

void ProductListModel::setSearch(const QString& s)
{
    if (s == m_search)
        return;
    m_search = s;
    refresh();
}

void ProductListModel::setSort(const QString& s)
{
    if (s == m_sort)
        return;
    m_sort = s;
    refresh();
}

void ProductListModel::setMaxPrice(int p)
{
    if (p == m_maxPrice)
        return;
    m_maxPrice = p;
    refresh();
}

void ProductListModel::setTodayOnly(bool t)
{
    if (t == m_todayOnly)
        return;
    m_todayOnly = t;
    refresh();
}

void ProductListModel::resetFilters()
{
    m_sort = QStringLiteral("pop");
    m_maxPrice = kPriceLimit;
    m_todayOnly = false;
    refresh();
}

void ProductListModel::refresh()
{
    QList<int> rows = fb::filterProducts(fb::products(), m_category, m_occasion, m_search, m_maxPrice, m_todayOnly, m_sort);
    if (m_favoritesOnly)
        rows.removeIf([this](int i) { return !m_shop->isFavorite(fb::products()[i].id); });
    if (m_homeOnly)
        rows.removeIf([](int i) { return !fb::products()[i].home; });
    beginResetModel();
    m_rows = rows;
    endResetModel();
    emit filterChanged();
    emit countChanged();
}

void ProductListModel::onFavoritesChanged()
{
    // в избранном меняется сам список, в каталоге — только сердечки
    if (m_favoritesOnly)
        refresh();
    else if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(int(m_rows.size()) - 1), { FavoriteRole });
}
