#include "models/BouquetBuilder.h"

#include <QVariantMap>

#include <algorithm>

#include "core/Packaging.h"

BouquetBuilder::BouquetBuilder(QObject* parent)
    : QObject(parent)
{
    connect(&m_flowers, &FlowerListModel::countsChanged, this, &BouquetBuilder::onCountsChanged);
}

QStringList BouquetBuilder::steps() const
{
    // Шаг «расположение» нужен только когда в букете два вида цветов и больше (REQ-FUNC-006)
    QStringList s { QStringLiteral("flowers") };
    if (m_flowers.flowerTypes() >= 2)
        s << QStringLiteral("arrange");
    s << QStringLiteral("pack") << QStringLiteral("color");
    return s;
}

bool BouquetBuilder::canGoNext() const
{
    if (stems() == 0)
        return false;
    if (stepName() == QLatin1String("pack") && m_pack == QLatin1String("paper"))
        return m_sheets >= minSheets();
    return true;
}

int BouquetBuilder::minSheets() const
{
    return fb::minSheets(stems());
}

int BouquetBuilder::packPrice() const
{
    if (m_pack == QLatin1String("paper"))
        return m_sheets * fb::kSheetPrice;
    if (m_pack == QLatin1String("basket"))
        return basketPrice();
    if (m_boxIndex >= 0)
        return fb::boxSizes()[m_boxIndex].price;
    return 0;
}

int BouquetBuilder::total() const
{
    // Упаковка входит в сумму с того шага, где её выбирают
    const bool packChosen = steps().indexOf(QStringLiteral("pack")) <= m_step && stems() > 0;
    return m_flowers.sum() + (packChosen ? packPrice() : 0);
}

void BouquetBuilder::setArrangement(const QString& a)
{
    if (a == m_arrangement)
        return;
    m_arrangement = a;
    emit changed();
}

void BouquetBuilder::setPack(const QString& p)
{
    if (p == m_pack)
        return;
    m_pack = p;
    // корзине по умолчанию подходит натуральный крафт
    if (m_pack == QLatin1String("basket") && m_colorIndex == 0)
        m_colorIndex = 3;
    emit changed();
}

void BouquetBuilder::setSheets(int n)
{
    n = std::clamp(n, 1, 12);
    if (n == m_sheets)
        return;
    m_sheets = n;
    m_sheetsTouched = true;
    emit changed();
}

QVariantList BouquetBuilder::boxes() const
{
    QVariantList list;
    const int fit = fb::smallestFitting(fb::boxSizes(), stems());
    for (int i = 0; i < fb::boxSizes().size(); ++i) {
        const fb::PackSize& b = fb::boxSizes()[i];
        list << QVariantMap { { "id", b.id }, { "maxStems", b.maxStems }, { "diameter", b.diameterCm },
                              { "price", b.price }, { "fits", b.maxStems >= stems() }, { "recommended", i == fit } };
    }
    return list;
}

void BouquetBuilder::setBoxIndex(int i)
{
    if (i < 0 || i >= fb::boxSizes().size() || fb::boxSizes()[i].maxStems < stems() || i == m_boxIndex)
        return;
    m_boxIndex = i;
    emit changed();
}

QString BouquetBuilder::basketSize() const
{
    const int i = fb::smallestFitting(fb::basketSizes(), stems());
    return i >= 0 ? fb::basketSizes()[i].id : QString();
}

int BouquetBuilder::basketPrice() const
{
    const int i = fb::smallestFitting(fb::basketSizes(), stems());
    return i >= 0 ? fb::basketSizes()[i].price : 0;
}

void BouquetBuilder::setColorIndex(int i)
{
    if (i == m_colorIndex)
        return;
    m_colorIndex = i;
    emit changed();
}

void BouquetBuilder::onCountsChanged()
{
    // Пока пользователь сам не менял число листов, держим его равным минимуму
    if (!m_sheetsTouched || m_sheets == 0)
        m_sheets = minSheets();
    // коробка, в которую букет больше не помещается, заменяется подходящей
    if (m_boxIndex < 0 || fb::boxSizes()[m_boxIndex].maxStems < stems())
        m_boxIndex = fb::smallestFitting(fb::boxSizes(), stems());
    m_step = std::min(m_step, int(steps().size()) - 1);
    emit changed();
}

void BouquetBuilder::next()
{
    if (!canGoNext() || m_step >= steps().size() - 1)
        return;
    ++m_step;
    emit changed();
}

void BouquetBuilder::back()
{
    if (m_step == 0)
        return;
    --m_step;
    emit changed();
}

void BouquetBuilder::reset()
{
    for (int r = 0; r < m_flowers.rowCount(); ++r)
        m_flowers.change(r, -FlowerListModel::kMaxPerType);
    m_step = 0;
    m_arrangement = QStringLiteral("mix");
    m_pack = QStringLiteral("paper");
    m_sheetsTouched = false;
    m_sheets = 0;
    m_colorIndex = 0;
    emit changed();
}
