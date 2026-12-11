#include "models/BouquetBuilder.h"

#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QStandardPaths>
#include <QUrl>
#include <QVariantMap>

#include <algorithm>

#include "core/BouquetLayout.h"
#include "core/Packaging.h"
#include "models/BouquetPhoto.h"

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
    // букет должен помещаться в выбранную коробку или корзину
    if (stepName() == QLatin1String("pack") && m_pack == QLatin1String("box"))
        return m_boxIndex >= 0;
    if (stepName() == QLatin1String("pack") && m_pack == QLatin1String("basket"))
        return fb::smallestFitting(fb::basketSizes(), stems()) >= 0;
    return true;
}

fb::BouquetRecipe BouquetBuilder::recipe() const
{
    fb::BouquetRecipe r;
    for (const FlowerListModel::Flower& f : m_flowers.items())
        if (f.count > 0)
            r.flowers << fb::StemGroup { f.id, f.count };
    r.pack = m_pack;
    r.sheets = m_sheets;
    r.box = m_boxIndex;
    r.color = m_colorIndex;
    return r;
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

void BouquetBuilder::clearGeneratedPhoto()
{
    if (m_generatedPhoto.isEmpty())
        return;
    m_generatedPhoto.clear();
    emit photoChanged();
}

void BouquetBuilder::setArrangement(const QString& a)
{
    if (a == m_arrangement)
        return;
    m_arrangement = a;
    clearGeneratedPhoto();
    emit changed();
}

void BouquetBuilder::setPack(const QString& p)
{
    if (p == m_pack || !m_settings.packs.contains(p))
        return;
    m_pack = p;
    // корзине по умолчанию подходит натуральный крафт
    if (m_pack == QLatin1String("basket") && m_colorIndex == 0 && m_settings.colorEnabled(fb::kKraftColor))
        m_colorIndex = fb::kKraftColor;
    clearGeneratedPhoto();
    emit changed();
}

void BouquetBuilder::applySettings(const fb::BuilderSettings& s)
{
    m_settings = s;
    // выбранная упаковка или цвет могли пропасть из продажи — берём первые доступные
    if (!m_settings.packs.contains(m_pack))
        m_pack = m_settings.packs.value(0);
    if (!m_settings.colorEnabled(m_colorIndex))
        m_colorIndex = int(m_settings.colors.indexOf(true));
    m_flowers.apply(s.flowers);   // countsChanged → changed
}

void BouquetBuilder::setSheets(int n)
{
    n = std::clamp(n, 1, 12);
    if (n == m_sheets)
        return;
    m_sheets = n;
    m_sheetsTouched = true;
    clearGeneratedPhoto();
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
    clearGeneratedPhoto();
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
    if (i == m_colorIndex || !m_settings.colorEnabled(i))
        return;
    m_colorIndex = i;
    clearGeneratedPhoto();
    emit changed();
}

QVariantList BouquetBuilder::colors() const
{
    // только варианты в продаже; каждый вариант несёт реальное фото, вид/фактуру и цвет
    QVariantList list;
    const QList<fb::PackVariant>& variants = fb::packVariants(m_pack);
    const QString photosBase = (fb::packBase().isEmpty() ? QStringLiteral("qrc:/qt/qml/FlowerBox/resources/pack/") : fb::packBase())
                               + QStringLiteral("photos/");
    for (int i = 0; i < fb::packColors().size(); ++i) {
        if (!m_settings.colorEnabled(i))
            continue;
        const fb::PackVariant v = variants.value(i);
        list << QVariantMap {
            { "name", fb::packColors()[i].name },
            { "color", fb::packColors()[i].hex },
            { "index", i },
            { "title", v.title },
            { "kind", v.kind },
            { "group", v.group },
            { "photo", photosBase + v.photo }
        };
    }
    return list;
}

QStringList BouquetBuilder::kindGroups() const
{
    QStringList groups { QStringLiteral("Все") };
    const QList<fb::PackVariant>& variants = fb::packVariants(m_pack);
    for (int i = 0; i < fb::packColors().size(); ++i) {
        if (!m_settings.colorEnabled(i))
            continue;
        const QString g = variants.value(i).group;
        if (!g.isEmpty() && !groups.contains(g))
            groups << g;
    }
    return groups;
}

QString BouquetBuilder::packPhoto(const QString& pack) const
{
    const QString base = fb::packBase().isEmpty() ? QStringLiteral("qrc:/qt/qml/FlowerBox/resources/pack/") : fb::packBase();
    return base + QStringLiteral("photos/") + fb::packTypePhoto(pack);
}

QVariantMap BouquetBuilder::preview() const
{
    QList<fb::StemGroup> heads;
    QList<fb::StemGroup> greens;
    for (const FlowerListModel::Flower& f : m_flowers.items())
        (f.green ? greens : heads) << fb::StemGroup { f.id, f.count };

    // до шага упаковки букет показывается в бумаге; лишние листы видны как веер, но не больше трёх
    const bool packChosen = steps().indexOf(QStringLiteral("pack")) <= m_step;
    QVariantMap spec = fb::previewSpec(heads, greens, m_arrangement, packChosen ? m_pack : QStringLiteral("paper"),
                                       m_colorIndex, std::clamp(m_sheets - fb::kMinSheets, 0, 3));
    if (!m_generatedPhoto.isEmpty())
        spec.insert(QStringLiteral("photo"), m_generatedPhoto);
    return spec;
}

QString BouquetBuilder::generatePhoto()
{
    if (stems() == 0)
        return {};
    QList<fb::StemGroup> heads;
    QList<fb::StemGroup> greens;
    for (const FlowerListModel::Flower& f : m_flowers.items())
        if (f.count > 0)
            (f.green ? greens : heads) << fb::StemGroup { f.id, f.count };

    const QImage img = fb::renderBouquetPhoto(heads, greens, m_arrangement, m_pack, m_colorIndex,
                                              std::clamp(m_sheets - fb::kMinSheets, 0, 3));
    if (img.isNull())
        return {};

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/generated");
    QDir().mkpath(dir);
    const QString path = QStringLiteral("%1/bouquet_%2_%3.jpg")
                             .arg(dir)
                             .arg(QDateTime::currentMSecsSinceEpoch())
                             .arg(++m_photoSeq);
    if (!img.save(path, "JPG", 90))
        return {};

    m_generatedPhoto = QUrl::fromLocalFile(path).toString();
    emit photoChanged();
    return m_generatedPhoto;
}

QVariantMap BouquetBuilder::mosaic() const
{
    QList<fb::StemGroup> heads;
    QList<fb::StemGroup> greens;
    QHash<QString, QString> colors;
    for (const FlowerListModel::Flower& f : m_flowers.items()) {
        (f.green ? greens : heads) << fb::StemGroup { f.id, f.count };
        colors.insert(f.id, fb::dotColor(f));
    }
    QVariantList dots;
    for (const fb::Dot& d : fb::mosaicLayout(heads, greens, m_arrangement))
        dots << QVariantMap { { "x", d.x }, { "y", d.y }, { "r", d.r }, { "green", d.green }, { "color", colors.value(d.sprite) } };
    // упаковка видна с шага упаковки, до него — бумага выбранного цвета
    const bool packChosen = steps().indexOf(QStringLiteral("pack")) <= m_step;
    return { { "dots", dots }, { "pack", packChosen ? m_pack : QStringLiteral("paper") },
             { "packColor", fb::packColors().value(m_colorIndex).hex } };
}

QString BouquetBuilder::summary() const
{
    QStringList flowers;
    QStringList greens;
    for (const FlowerListModel::Flower& f : m_flowers.items()) {
        if (f.count == 0)
            continue;
        if (f.green)
            greens << f.one;
        else
            flowers << QString::number(f.count) + ' ' + fb::plural(f.count, f.one, f.few, f.many);
    }
    QString s = flowers.join(QStringLiteral(" + "));
    if (!greens.isEmpty())
        s += (s.isEmpty() ? QString() : QStringLiteral(" · ")) + greens.join(QStringLiteral(", "));
    return s;
}

QString BouquetBuilder::packSummary() const
{
    const QString color = fb::packColors().value(m_colorIndex).adjective;
    const QString kind = fb::packVariants(m_pack).value(m_colorIndex).kind.toLower();
    if (m_pack == QLatin1String("basket"))
        return QStringLiteral("корзина %1 (%2) · %3").arg(basketSize(), kind, color);
    if (m_pack == QLatin1String("box") && m_boxIndex >= 0)
        return QStringLiteral("коробка %1 (%2) · %3").arg(fb::boxSizes()[m_boxIndex].id, kind, color);
    return QStringLiteral("бумага (%1), %2 %3 · %4")
        .arg(kind).arg(m_sheets).arg(fb::plural(m_sheets, QStringLiteral("лист"), QStringLiteral("листа"), QStringLiteral("листов")), color);
}

void BouquetBuilder::onCountsChanged()
{
    clearGeneratedPhoto();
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
    m_pack = m_settings.packs.value(0);
    m_sheetsTouched = false;
    m_sheets = 0;
    m_colorIndex = int(m_settings.colors.indexOf(true));
    clearGeneratedPhoto();
    emit changed();
}
