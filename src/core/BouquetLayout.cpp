#include "core/BouquetLayout.h"

#include "core/Flowers.h"

#include <QtMath>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace fb {

namespace {

struct Slot {
    double x;
    double y;
};

// Места для головок, от центра букета к краям
QList<Slot> headSlots()
{
    QList<Slot> s { { 100, 88 }, { 78, 78 }, { 122, 78 }, { 100, 62 }, { 60, 96 }, { 140, 96 }, { 86, 104 }, { 114, 104 },
                    { 70, 60 }, { 130, 60 }, { 100, 44 }, { 52, 76 }, { 148, 76 }, { 84, 46 }, { 116, 46 } };
    const auto dist = [](const Slot& a) { return std::hypot(a.x - 100, a.y - 80); };
    std::stable_sort(s.begin(), s.end(), [&](const Slot& a, const Slot& b) { return dist(a) < dist(b); });
    return s;
}

// Сколько головок каждого вида видно: пропорционально количеству, но хотя бы одна
QList<int> visibleCounts(const QList<StemGroup>& heads, int cap)
{
    const int all = std::accumulate(heads.begin(), heads.end(), 0, [](int s, const StemGroup& g) { return s + g.count; });
    const int n = std::min(all, cap);
    QList<int> res;
    for (const StemGroup& g : heads)
        res << std::max(1, qRound(double(g.count) * n / all));
    int diff = std::accumulate(res.begin(), res.end(), 0) - n;
    while (diff != 0) {
        int& biggest = *std::max_element(res.begin(), res.end());
        if (diff > 0 && biggest > 1) {
            --biggest;
            --diff;
        } else if (diff < 0) {
            ++biggest;
            ++diff;
        } else {
            break;
        }
    }
    return res;
}

struct GreenSlot {
    double x;
    double y;
    double rotation;
};

// Поворот цветка (в градусах, по часовой), при котором стебель от головки (x, y) идёт в точку связки букета
double stemAngle(double x, double y)
{
    return qRadiansToDegrees(std::atan2(-(kBindX - x), kBindY - y));
}

}  // namespace

QList<Placed> bouquetLayout(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement)
{
    QList<Placed> out;
    const auto total = [](const QList<StemGroup>& gs) {
        return std::accumulate(gs.begin(), gs.end(), 0, [](int s, const StemGroup& g) { return s + g.count; });
    };
    if (total(heads) + total(greens) == 0)
        return out;

    // Зелень: до трёх веток каждого вида позади цветов, тоже сходится к упаковке;
    // у каждого вида зелени — свой набор мест (имя slots занято макросом Qt)
    static const QList<QList<GreenSlot>> greenSpots {
        { { 56, 72, 0 }, { 144, 72, 0 }, { 100, 46, 0 } },
        { { 70, 60, 0 }, { 130, 60, 0 }, { 100, 42, 0 } },
        { { 42, 90, 0 }, { 158, 90, 0 }, { 84, 52, 0 } },
    };
    int greenKind = 0;
    for (const StemGroup& g : greens) {
        if (g.count <= 0)
            continue;
        const QList<GreenSlot>& spots = greenSpots[greenKind++ % greenSpots.size()];
        for (int k = 0; k < std::min(3, g.count); ++k)
            out << Placed { g.sprite, spots[k].x, spots[k].y, stemAngle(spots[k].x, spots[k].y), 1.0 };
    }

    QList<StemGroup> shown;
    for (const StemGroup& g : heads)
        if (g.count > 0)
            shown << g;
    if (shown.isEmpty())
        return out;

    const QList<int> counts = visibleCounts(shown, kVisibleHeads);
    const QString mode = shown.size() > 1 ? arrangement : QStringLiteral("mix");

    // Места: для «по сторонам» — слева направо, для «ярусами» — сверху вниз
    QList<Slot> places = headSlots();
    if (mode == QLatin1String("sides"))
        std::stable_sort(places.begin(), places.end(), [](const Slot& a, const Slot& b) { return a.x < b.x; });
    if (mode == QLatin1String("rows"))
        std::stable_sort(places.begin(), places.end(), [](const Slot& a, const Slot& b) { return a.y < b.y; });

    // Очерёдность видов: вперемешку — по одному каждого по кругу, иначе — группами
    QStringList order;
    if (mode == QLatin1String("mix")) {
        QList<int> left = counts;
        while (order.size() < places.size() && std::any_of(left.begin(), left.end(), [](int n) { return n > 0; }))
            for (int i = 0; i < shown.size(); ++i)
                if (left[i] > 0 && order.size() < places.size()) {
                    order << shown[i].sprite;
                    --left[i];
                }
    } else {
        for (int i = 0; i < shown.size(); ++i)
            for (int k = 0; k < counts[i]; ++k)
                order << shown[i].sprite;
    }

    const int n = std::min(int(order.size()), int(places.size()));
    const double scale = n <= 3 ? 1.2 : n <= 7 ? 1.05 : 0.9;
    QList<Placed> flowers;
    for (int k = 0; k < n; ++k) {
        // стебель смотрит в точку связки, с лёгким разбросом, чтобы букет не выглядел «по линейке»
        const double jitter = (k * 17) % 9 - 4;
        flowers << Placed { order[k], places[k].x, places[k].y, stemAngle(places[k].x, places[k].y) + jitter, scale };
    }
    // верхние рисуются первыми, нижние ложатся поверх
    std::stable_sort(flowers.begin(), flowers.end(), [](const Placed& a, const Placed& b) { return a.y < b.y; });
    return out << flowers;
}

QList<Dot> mosaicLayout(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement)
{
    QList<Dot> out;
    QList<StemGroup> shown;
    for (const StemGroup& g : heads)
        if (g.count > 0)
            shown << g;
    QList<StemGroup> leaves;
    for (const StemGroup& g : greens)
        if (g.count > 0)
            leaves << g;
    if (shown.isEmpty() && leaves.isEmpty())
        return out;

    // сколько точек каждого вида: все стебли, а если их больше kMosaicMax — пропорционально
    const int all = std::accumulate(shown.begin(), shown.end(), 0, [](int s, const StemGroup& g) { return s + g.count; });
    QList<int> counts;
    if (all > kMosaicMax)
        counts = visibleCounts(shown, kMosaicMax);
    else
        for (const StemGroup& g : shown)
            counts << g.count;
    const int n = std::accumulate(counts.begin(), counts.end(), 0);

    // кольца: в k-м кольце 6k мест; последнее кольцо заполняется равномерно, без дыры с одной стороны
    int rings = 0;
    while (1 + 3 * rings * (rings + 1) < n)
        ++rings;
    const double step = rings ? kMosaicRadius / (rings + 0.5) : kMosaicRadius;
    const double r = rings ? step * 0.47 : std::min(28.0, kMosaicRadius * 0.4);
    QList<Slot> places;
    if (n > 0)
        places << Slot { 100, 100 };
    for (int k = 1; k <= rings; ++k) {
        const int inRing = 6 * k;
        const int take = k < rings ? inRing : n - int(places.size());
        for (int i = 0; i < take; ++i) {
            // −90°: кольцо начинается сверху; лёгкий сдвиг от кольца к кольцу, чтобы точки не шли лучами
            const double a = qDegreesToRadians(-90.0 + 360.0 * (i + 0.5 * (k % 2)) / take);
            places << Slot { 100 + k * step * std::cos(a), 100 + k * step * std::sin(a) };
        }
    }

    // какие места достаются каждому виду
    if (arrangement == QLatin1String("sides"))
        std::stable_sort(places.begin(), places.end(), [](const Slot& a, const Slot& b) { return qRound(a.x * 10) < qRound(b.x * 10); });
    else if (arrangement == QLatin1String("rows"))
        std::stable_sort(places.begin(), places.end(), [](const Slot& a, const Slot& b) { return qRound(a.y * 10) < qRound(b.y * 10); });
    QStringList order;
    if (arrangement == QLatin1String("mix") || shown.size() < 2) {
        QList<int> left = counts;
        while (order.size() < n)
            for (int i = 0; i < shown.size(); ++i)
                if (left[i] > 0) {
                    order << shown[i].sprite;
                    --left[i];
                }
    } else {
        for (int i = 0; i < shown.size(); ++i)
            for (int k = 0; k < counts[i]; ++k)
                order << shown[i].sprite;
    }

    // зелень — кольцо листьев вокруг цветов, виды по очереди, не больше 24 веток
    const int green = std::min(24, std::accumulate(leaves.begin(), leaves.end(), 0, [](int s, const StemGroup& g) { return s + g.count; }));
    QStringList greenOrder;
    QList<int> left;
    for (const StemGroup& g : leaves)
        left << g.count;
    while (greenOrder.size() < green)
        for (int i = 0; i < leaves.size() && greenOrder.size() < green; ++i)
            if (left[i] > 0) {
                greenOrder << leaves[i].sprite;
                --left[i];
            }
    const double greenRadius = (n > 0 ? (rings + 0.55) * step : 0) + (n > 0 ? 6 : 30);
    for (int i = 0; i < green; ++i) {
        const double a = qDegreesToRadians(-90.0 + 360.0 * (i + 0.5) / green);
        out << Dot { greenOrder[i], 100 + greenRadius * std::cos(a), 100 + greenRadius * std::sin(a), std::max(7.0, r * 0.75), true };
    }
    for (int i = 0; i < n; ++i)
        out << Dot { order[i], places[i].x, places[i].y, r, false };
    return out;
}

QVariantMap previewSpec(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement,
                        const QString& pack, int color, int extraSheets)
{
    QVariantList layout;
    for (const Placed& p : bouquetLayout(heads, greens, arrangement))
        layout << QVariantMap { { "sprite", p.sprite }, { "image", spriteUrl(p.sprite) }, { "x", p.x }, { "y", p.y },
                                { "rotation", p.rotation }, { "scale", p.scale } };
    return { { "layout", layout }, { "pack", pack }, { "color", color }, { "extraSheets", extraSheets }, { "packBase", packBase() } };
}

}  // namespace fb
