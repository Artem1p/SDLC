#include "models/FlowerListModel.h"

#include <algorithm>

FlowerListModel::FlowerListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

void FlowerListModel::apply(const QList<fb::FlowerKind>& kinds)
{
    QList<Flower> next;
    for (const fb::FlowerKind& k : kinds) {
        Flower f;
        static_cast<fb::FlowerKind&>(f) = k;
        const auto old = std::find_if(m_items.begin(), m_items.end(), [&](const Flower& x) { return x.id == k.id; });
        f.count = old == m_items.end() ? 0 : old->count;
        next << f;
    }
    beginResetModel();
    m_items = next;
    endResetModel();
    emit countsChanged();
}
int FlowerListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant FlowerListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Flower& f = m_items[index.row()];
    switch (role) {
    case IdRole: return f.id;
    case NameRole: return f.name;
    case PriceRole: return f.price;
    case GreenRole: return f.green;
    case CountRole: return f.count;
    // первая строка зелени — над ней в списке выводится подзаголовок
    case GroupStartRole: return f.green && (index.row() == 0 || !m_items[index.row() - 1].green);
    case SpriteRole: return fb::thumbUrl(f.id);    // квадратное фото бутона для списка
    case ColorRole: return fb::dotColor(f);        // цвет точки цветка в мозаике букета
    }
    return {};
}

QHash<int, QByteArray> FlowerListModel::roleNames() const
{
    return { { IdRole, "flowerId" }, { NameRole, "name" }, { PriceRole, "price" },
             { GreenRole, "green" }, { CountRole, "count" },
             { GroupStartRole, "groupStart" }, { SpriteRole, "sprite" }, { ColorRole, "dotColor" } };
}

void FlowerListModel::change(int row, int delta)
{
    if (row >= 0 && row < m_items.size())
        setCount(row, m_items[row].count + delta);
}

void FlowerListModel::setCount(int row, int count)
{
    if (row < 0 || row >= m_items.size())
        return;
    Flower& f = m_items[row];
    const int next = std::clamp(count, 0, kMaxPerType);
    if (next == f.count)
        return;
    f.count = next;
    const QModelIndex i = index(row);
    emit dataChanged(i, i, { CountRole });
    emit countsChanged();
}

int FlowerListModel::stems() const
{
    int n = 0;
    for (const Flower& f : m_items)
        n += f.count;
    return n;
}

int FlowerListModel::flowerTypes() const
{
    return int(std::count_if(m_items.begin(), m_items.end(),
                             [](const Flower& f) { return !f.green && f.count > 0; }));
}

int FlowerListModel::sum() const
{
    int s = 0;
    for (const Flower& f : m_items)
        s += f.count * f.price;
    return s;
}
