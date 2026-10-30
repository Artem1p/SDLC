#include "models/FlowerListModel.h"

#include <algorithm>

FlowerListModel::FlowerListModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_items {
        { "rose",  tr("Розы"),          6,  false, "#cf4f80" },
        { "blush", tr("Пудровые розы"), 6,  false, "#f2a9bf" },
        { "cream", tr("Кремовые розы"), 6,  false, "#f3c9a8" },
        { "peony", tr("Пионы"),         12, false, "#f9c4d6" },
        { "tulip", tr("Тюльпаны"),      4,  false, "#f37ea3" },
        { "daisy", tr("Ромашки"),       3,  false, "#fff3c4" },
        { "gyps",  tr("Гипсофила"),     5,  true,  "#e8eee9" },
        { "euca",  tr("Эвкалипт"),      4,  true,  "#a9c4b4" },
    }
{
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
    case ColorRole: return f.color;
    // первая строка зелени — над ней в списке выводится подзаголовок
    case GroupStartRole: return f.green && (index.row() == 0 || !m_items[index.row() - 1].green);
    }
    return {};
}

QHash<int, QByteArray> FlowerListModel::roleNames() const
{
    return { { IdRole, "flowerId" }, { NameRole, "name" }, { PriceRole, "price" },
             { GreenRole, "green" }, { CountRole, "count" }, { ColorRole, "dotColor" },
             { GroupStartRole, "groupStart" } };
}

void FlowerListModel::change(int row, int delta)
{
    if (row < 0 || row >= m_items.size())
        return;
    Flower& f = m_items[row];
    const int next = std::clamp(f.count + delta, 0, kMaxPerType);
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
