#include "models/BouquetPhoto.h"

#include "core/Flowers.h"
#include "core/Packaging.h"

#include <QColor>
#include <QHash>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QUrl>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace fb {

namespace {

constexpr int kCanvas = 720;

// Загружает картинку по qrc:/..., :/..., file:///... или обычному пути
QImage loadAnyImage(const QString& urlOrPath)
{
    if (urlOrPath.isEmpty())
        return {};
    if (urlOrPath.startsWith(QLatin1String("qrc:/")))
        return QImage(QLatin1Char(':') + urlOrPath.mid(4));
    if (urlOrPath.startsWith(QLatin1String(":/")))
        return QImage(urlOrPath);
    if (urlOrPath.startsWith(QLatin1String("file:")))
        return QImage(QUrl(urlOrPath).toLocalFile());
    return QImage(urlOrPath);
}

// Быстрое мягкое размытие альфа-канала для естественных студийных теней (уменьшение -> сглаживание -> увеличение)
QImage makeSoftShadow(const QImage& item, int alphaStrength)
{
    if (item.isNull())
        return {};
    const int sw = std::max(8, item.width() / 5);
    const int sh = std::max(8, item.height() / 5);
    QImage small = item.scaled(sw, sh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                       .convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < sh; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(small.scanLine(y));
        for (int x = 0; x < sw; ++x) {
            const int a = (qAlpha(line[x]) * alphaStrength) / 255;
            line[x] = qRgba(22, 14, 14, std::clamp(a, 0, 255));
        }
    }

    // Двухпроходное box-размытие на уменьшенной копии даёт мягкую гауссову полутень за <0.1 мс
    QImage tmp = small;
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 1; y < sh - 1; ++y) {
            const QRgb* p0 = reinterpret_cast<const QRgb*>(small.constScanLine(y - 1));
            const QRgb* p1 = reinterpret_cast<const QRgb*>(small.constScanLine(y));
            const QRgb* p2 = reinterpret_cast<const QRgb*>(small.constScanLine(y + 1));
            QRgb* dst = reinterpret_cast<QRgb*>(tmp.scanLine(y));
            for (int x = 1; x < sw - 1; ++x) {
                const int sum = qAlpha(p0[x - 1]) + qAlpha(p0[x]) + qAlpha(p0[x + 1])
                              + qAlpha(p1[x - 1]) + qAlpha(p1[x]) + qAlpha(p1[x + 1])
                              + qAlpha(p2[x - 1]) + qAlpha(p2[x]) + qAlpha(p2[x + 1]);
                dst[x] = qRgba(22, 14, 14, sum / 9);
            }
        }
        small = tmp;
    }

    return small.scaled(item.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

QImage adjustBrightness(const QImage& src, double factor)
{
    if (src.isNull() || qAbs(factor - 1.0) < 0.015)
        return src;
    QImage out = src.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < out.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            const int a = qAlpha(line[x]);
            if (a == 0)
                continue;
            const int r = std::clamp(int(qRed(line[x]) * factor), 0, 255);
            const int g = std::clamp(int(qGreen(line[x]) * factor), 0, 255);
            const int b = std::clamp(int(qBlue(line[x]) * factor), 0, 255);
            line[x] = qRgba(r, g, b, a);
        }
    }
    return out;
}

// Выделяет пышный бутон из полного спрайта цветка (480×780 RGBA) с мягким сведением нижнего края
QImage extractBloomHead(const QImage& sprite)
{
    if (sprite.isNull())
        return {};
    const QImage img = sprite.convertToFormat(QImage::Format_ARGB32);
    const int w = img.width();
    const int h = img.height();

    int minX = w, minY = h, maxX = -1, maxY = -1;
    QVector<int> rowColoredWidth(h, 0);

    for (int y = 0; y < h; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        int left = w, right = -1;
        for (int x = 0; x < w; ++x) {
            const int a = qAlpha(line[x]);
            if (a > 24) {
                minX = std::min(minX, x);
                maxX = std::max(maxX, x);
                minY = std::min(minY, y);
                maxY = std::max(maxY, y);
                const int r = qRed(line[x]);
                const int g = qGreen(line[x]);
                const int b = qBlue(line[x]);
                // Лепестки (не тёмно-зелёный стебель)
                const bool isStemGreen = (g > r + 16) && (g > b + 18) && (y > h / 4);
                if (!isStemGreen) {
                    left = std::min(left, x);
                    right = std::max(right, x);
                }
            }
        }
        if (right >= left)
            rowColoredWidth[y] = right - left + 1;
    }

    if (maxX < minX || maxY < minY)
        return {};

    // Находим максимальную ширину бутона в верхней половине и точку перехода в стебель
    int peakW = 0;
    const int searchLimit = std::min(maxY, minY + int((maxY - minY) * 0.55));
    for (int y = minY; y <= searchLimit; ++y)
        peakW = std::max(peakW, rowColoredWidth[y]);

    int headBottom = std::min(maxY, minY + std::max(140, int((maxY - minY) * 0.42)));
    if (peakW > 40) {
        int peakY = minY;
        for (int y = minY; y <= searchLimit; ++y) {
            if (rowColoredWidth[y] >= peakW * 0.85)
                peakY = y;
        }
        for (int y = peakY + 10; y <= std::min(maxY, minY + int((maxY - minY) * 0.60)); ++y) {
            if (rowColoredWidth[y] < peakW * 0.28) {
                headBottom = y + 12;
                break;
            }
        }
    }
    headBottom = std::clamp(headBottom, std::min(maxY, minY + 90), maxY);

    // Находим точные левую/правую границы самого бутона (без широко торчащих нижних листьев)
    int hMinX = w, hMaxX = -1;
    for (int y = minY; y <= headBottom; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = minX; x <= maxX; ++x) {
            if (qAlpha(line[x]) > 24) {
                hMinX = std::min(hMinX, x);
                hMaxX = std::max(hMaxX, x);
            }
        }
    }
    if (hMaxX < hMinX) {
        hMinX = minX;
        hMaxX = maxX;
    }

    QImage head = img.copy(hMinX, minY, hMaxX - hMinX + 1, headBottom - minY + 1);
    const int feather = std::min(16, head.height() / 5);
    for (int i = 0; i < feather; ++i) {
        const int y = head.height() - 1 - i;
        const double k = double(i + 1) / double(feather + 1);
        QRgb* line = reinterpret_cast<QRgb*>(head.scanLine(y));
        for (int x = 0; x < head.width(); ++x)
            line[x] = qRgba(qRed(line[x]), qGreen(line[x]), qBlue(line[x]), int(qAlpha(line[x]) * k));
    }
    return head;
}

// Запасной фотореалистичный бутон (если в юнит-тесте у цветка нет реального PNG на диске)
QImage fallbackBloom(const QColor& baseCol)
{
    QImage img(180, 180, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int rings = 4;
    for (int r = rings; r >= 0; --r) {
        const int petals = 5 + r;
        const double rad = 22.0 + r * 14.0;
        for (int i = 0; i < petals; ++i) {
            const double ang = (i * 2.0 * M_PI / petals) + r * 0.55;
            const QPointF c(90 + std::cos(ang) * rad * 0.48, 90 + std::sin(ang) * rad * 0.44);
            QRadialGradient gr(c, rad * 0.72);
            gr.setColorAt(0.0, baseCol.lighter(116 - r * 4));
            gr.setColorAt(0.7, baseCol.darker(102 + r * 7));
            gr.setColorAt(1.0, baseCol.darker(132 + r * 8));
            p.setPen(Qt::NoPen);
            p.setBrush(gr);
            p.save();
            p.translate(c);
            p.rotate(qRadiansToDegrees(ang) + 40);
            p.drawEllipse(QPointF(0, 0), rad * 0.60, rad * 0.46);
            p.restore();
        }
    }
    return img.convertToFormat(QImage::Format_ARGB32);
}

// Листья розы из встроенного фото для естественной зелёной «подушки» по краям корзины/коробки
QImage loadBuiltinRoseLeaves()
{
    static QImage cached;
    if (!cached.isNull())
        return cached;
    const QImage rose = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/flowers/roseRed.png"))
                            .convertToFormat(QImage::Format_ARGB32);
    if (!rose.isNull() && rose.height() >= 560) {
        cached = rose.copy(12, 268, rose.width() - 24, 294);
        // Мягко сводим верхние 28 пикселей (чтобы обрезанный кончик стебля не выступал за листья)
        for (int y = 0; y < std::min(28, cached.height()); ++y) {
            const double k = double(y) / 28.0;
            QRgb* ln = reinterpret_cast<QRgb*>(cached.scanLine(y));
            for (int x = 0; x < cached.width(); ++x)
                ln[x] = qRgba(qRed(ln[x]), qGreen(ln[x]), qBlue(ln[x]), int(qAlpha(ln[x]) * k));
        }
    }
    return cached;
}

QImage loadBuiltinEuca()
{
    static QImage cached;
    if (!cached.isNull())
        return cached;
    const QImage euca = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/flowers/euca.png"))
                            .convertToFormat(QImage::Format_ARGB32);
    if (!euca.isNull())
        cached = euca.copy(95, 10, 290, 500);
    return cached;
}

void stampTransformed(QPainter& painter, const QImage& src, double cx, double cy, double targetSize,
                      double angleDeg, bool mirror, double brightness, int shadowAlpha = 95,
                      QPointF shadowOff = QPointF(5, 11))
{
    if (src.isNull() || targetSize < 6)
        return;
    QImage im = mirror ? src.flipped(Qt::Horizontal) : src;
    im = adjustBrightness(im, brightness);

    const double ratio = double(im.height()) / std::max(1, im.width());
    const int tw = std::max(8, qRound(targetSize));
    const int th = std::max(8, qRound(targetSize * std::clamp(ratio, 0.72, 1.38)));
    QImage scaled = im.scaled(tw, th, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    QTransform tr;
    tr.rotate(angleDeg);
    QImage rotated = scaled.transformed(tr, Qt::SmoothTransformation);

    if (shadowAlpha > 0) {
        const QImage sh = makeSoftShadow(rotated, shadowAlpha);
        painter.drawImage(QPointF(cx - sh.width() / 2.0 + shadowOff.x(),
                                  cy - sh.height() / 2.0 + shadowOff.y()), sh);
    }
    painter.drawImage(QPointF(cx - rotated.width() / 2.0, cy - rotated.height() / 2.0), rotated);
}

// Калиброванная 3D-геометрия горловины и переднего бортика для всех 16 реальных фото коробок и корзин
struct ContainerGeom {
    double cx, cy, rx, ry, domeH;
    double y0, ym, y1;
    bool hasFrontMask;
    int handleMode;   // 0=нет, 1=правая дуга корзины, 2=левая дуга корзины, 4=планка деревянного ящика
};

ContainerGeom containerGeom(const QString& pack, int idx)
{
    const int i = std::clamp(idx, 0, 7);
    if (pack == QLatin1String("box")) {
        static const ContainerGeom boxes[8] = {
            { 0.325, 0.375, 0.215, 0.085, 0.21, 0.375, 0.455, 0.375, true, 0 }, // box_0 пудровая шляпная
            { 0.500, 0.335, 0.250, 0.088, 0.22, 0.352, 0.436, 0.352, true, 0 }, // box_1 розовый бархат
            { 0.395, 0.435, 0.215, 0.095, 0.21, 0.415, 0.560, 0.395, true, 0 }, // box_2 белая квадратная
            { 0.628, 0.505, 0.225, 0.095, 0.21, 0.500, 0.595, 0.500, true, 0 }, // box_3 крафтовая шляпная
            { 0.515, 0.415, 0.225, 0.080, 0.21, 0.415, 0.475, 0.405, true, 0 }, // box_4 лавандовая сумочка
            { 0.372, 0.505, 0.225, 0.095, 0.21, 0.500, 0.595, 0.500, true, 0 }, // box_5 мятная шляпная
            { 0.500, 0.335, 0.250, 0.088, 0.22, 0.352, 0.436, 0.352, true, 0 }, // box_6 голубой велюр
            { 0.675, 0.375, 0.215, 0.085, 0.21, 0.375, 0.455, 0.375, true, 0 }, // box_7 графитовая шляпная
        };
        return boxes[i];
    }
    static const ContainerGeom baskets[8] = {
        { 0.500, 0.575, 0.295, 0.125, 0.22, 0.555, 0.675, 0.555, true, 0 }, // basket_0 пудровое лукошко
        { 0.500, 0.485, 0.320, 0.135, 0.23, 0.470, 0.615, 0.470, true, 0 }, // basket_1 розовый ротанг
        { 0.500, 0.505, 0.330, 0.125, 0.22, 0.485, 0.625, 0.500, true, 2 }, // basket_2 белёная лоза
        { 0.500, 0.505, 0.330, 0.125, 0.22, 0.500, 0.625, 0.485, true, 1 }, // basket_3 натуральная ива
        { 0.500, 0.398, 0.335, 0.105, 0.22, 0.390, 0.495, 0.390, true, 0 }, // basket_4 лавандовое кашпо
        { 0.495, 0.548, 0.270, 0.110, 0.21, 0.540, 0.655, 0.505, true, 4 }, // basket_5 мятный деревянный ящик
        { 0.500, 0.485, 0.320, 0.135, 0.23, 0.470, 0.615, 0.470, true, 0 }, // basket_6 голубая плетёная
        { 0.500, 0.575, 0.295, 0.125, 0.22, 0.555, 0.675, 0.555, true, 0 }, // basket_7 графитовая лоза
    };
    return baskets[i];
}

// Рисует реалистичный купол букета (зелень + все выбранные цветы в 3D-перспективе)
struct DomeSpec {
    double cx, cy, rx, ry, domeH;
};

struct PlacedBloom {
    QString sprite;
    double dx, dy;
    double px, py;
    double size;
    double angle;
    double brightness;
    bool mirror;
};

QVector<PlacedBloom> buildDomeBlooms(const QList<StemGroup>& heads, const QString& arrangement, const DomeSpec& d,
                                     QHash<QString, QImage>* bloomCache)
{
    QVector<PlacedBloom> result;

    // Ограничиваем число видимых на фото бутонов 37 штуками (сохраняя пропорции видов),
    // чтобы при 15 розах были видны ровно все 15 роз, а при 51 розе бутоны оставались крупными
    const int totalStems = std::accumulate(heads.begin(), heads.end(), 0,
                                           [](int s, const StemGroup& g) { return s + std::max(0, g.count); });
    if (totalStems <= 0)
        return result;

    QList<StemGroup> capped = heads;
    if (totalStems > 37) {
        for (StemGroup& g : capped)
            if (g.count > 0)
                g.count = std::max(1, qRound(g.count * 37.0 / totalStems));
    }

    const QList<Dot> dots = mosaicLayout(capped, {}, arrangement);
    int flowerDots = 0;
    for (const Dot& dt : dots)
        if (!dt.green)
            ++flowerDots;
    if (flowerDots == 0)
        return result;

    // Размер одного бутона автоматически подстраивается под плотность купола
    const double fillFactor = flowerDots == 1 ? 0.92
                            : flowerDots <= 3 ? 0.74
                            : flowerDots <= 7 ? 0.60
                            : flowerDots <= 15 ? 0.48
                            : flowerDots <= 25 ? 0.40
                            : 0.35;
    const double baseBloomSize = d.rx * 2.0 * fillFactor * 0.60;

    int idx = 0;
    for (const Dot& dt : dots) {
        if (dt.green)
            continue;
        if (!bloomCache->contains(dt.sprite)) {
            QImage head = extractBloomHead(loadAnyImage(spriteUrl(dt.sprite)));
            if (head.isNull()) {
                FlowerKind fk;
                fk.id = dt.sprite;
                head = fallbackBloom(QColor(dotColor(fk)));
            }
            bloomCache->insert(dt.sprite, head);
        }

        const double dx = std::clamp((dt.x - 100.0) / 70.0, -1.0, 1.0);
        const double dy = std::clamp((dt.y - 100.0) / 70.0, -1.0, 1.0);
        const double r2 = std::min(1.0, dx * dx + dy * dy);

        // Равномерно заполняем всю горловину от дальнего края до самого переднего бортика без пустых просветов:
        // центр купола приподнят, а передний ряд (dy -> +1) мягко ложится прямо на переднюю кромку упаковки
        const double domeLift = (1.0 - r2) * d.domeH * 0.62 + std::max(0.0, -dy) * d.domeH * 0.34;
        const double jx = ((idx * 37) % 11 - 5) * 1.0;
        const double jy = ((idx * 53) % 9 - 4) * 0.8;
        const double px = d.cx + dx * d.rx * 0.82 + jx;
        const double py = d.cy + dy * (d.ry * 0.84 + d.domeH * 0.14) - domeLift + jy;

        const double depthT = (dy + 1.0) * 0.5;   // 0 — дальний ряд, 1 — передний край
        const double perspScale = 0.88 + 0.18 * depthT;
        const double brightness = 0.86 + 0.16 * depthT;
        const double angle = dx * 20.0 + ((idx * 29) % 13 - 6);

        result.push_back({ dt.sprite, dx, dy, px, py, baseBloomSize * perspScale, angle, brightness, (idx % 2) == 1 });
        ++idx;
    }

    // Сортируем от дальних (верхних по dy) к ближним (переднему бортику)
    std::stable_sort(result.begin(), result.end(), [](const PlacedBloom& a, const PlacedBloom& b) {
        return a.dy < b.dy;
    });
    return result;
}

void drawFoliageBed(QPainter& painter, const QList<StemGroup>& greens, const DomeSpec& d)
{
    // Тёмно-зелёная флористическая глубина внутри упаковки
    {
        QPainterPath pit;
        pit.addEllipse(QPointF(d.cx, d.cy + d.ry * 0.08), d.rx * 0.92, d.ry * 0.92);
        QRadialGradient gr(QPointF(d.cx, d.cy), d.rx);
        gr.setColorAt(0.0, QColor(18, 34, 18, 240));
        gr.setColorAt(0.75, QColor(24, 44, 22, 210));
        gr.setColorAt(1.0, QColor(24, 44, 22, 0));
        painter.fillPath(pit, gr);
    }

    // Кольцо настоящих листьев розы по периметру купола
    const QImage roseLeaves = loadBuiltinRoseLeaves();
    if (!roseLeaves.isNull()) {
        const double angles[] = { -152, -124, -90, -56, -28, 155, 25 };
        for (int i = 0; i < 7; ++i) {
            const double rad = qDegreesToRadians(angles[i]);
            const double lx = d.cx + std::cos(rad) * d.rx * 0.88;
            const double ly = d.cy + std::sin(rad) * d.ry * 0.85 - d.domeH * 0.16;
            const double tilt = std::cos(rad) * 38.0;
            stampTransformed(painter, roseLeaves, lx, ly, d.rx * 0.92, tilt, (i % 2) == 1, 0.82, 70);
        }
    }

    // Если покупатель добавил свою зелень (эвкалипт, гипсофилу и др.) — рисуем ветки зелени вокруг букета
    int gIdx = 0;
    for (const StemGroup& g : greens) {
        if (g.count <= 0)
            continue;
        QImage spr = extractBloomHead(loadAnyImage(spriteUrl(g.sprite)));
        if (spr.isNull())
            spr = loadBuiltinEuca();
        if (spr.isNull())
            continue;
        const int branches = std::clamp(g.count * 2, 2, 10);
        for (int k = 0; k < branches; ++k) {
            const double a = qDegreesToRadians(-165.0 + (210.0 * k) / std::max(1, branches - 1) + gIdx * 14.0);
            const double gx = d.cx + std::cos(a) * d.rx * 1.04;
            const double gy = d.cy + std::sin(a) * d.ry * 0.95 - d.domeH * 0.28;
            stampTransformed(painter, spr, gx, gy, d.rx * 0.68, std::cos(a) * 44.0, (k % 2) == 1, 0.94, 55);
        }
        ++gIdx;
    }
}

// ---------- Рендер букета в реальной бумаге/плёнке (paper_0..7.jpg) ----------
// Создаёт бесшовный квадрат реальной фактуры бумаги без светлых углов студийного стола
QImage preparePaperSwatch(const QImage& rawPhoto, int ci)
{
    const QColor baseCol(packColors().value(ci).hex);
    QImage swatch(280, 280, QImage::Format_ARGB32);
    swatch.fill(baseCol);
    if (rawPhoto.isNull())
        return swatch;

    // Берём центральную область реального фото бумаги, где видна сама фактура (глянец, жатая тишью, калька, крафт)
    const int cw = int(rawPhoto.width() * 0.52);
    const int ch = int(rawPhoto.height() * 0.52);
    const QImage center = rawPhoto.copy((rawPhoto.width() - cw) / 2, (rawPhoto.height() - ch) / 2, cw, ch)
                              .scaled(280, 280, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                              .convertToFormat(QImage::Format_ARGB32);

    // Считаем среднюю яркость образца и переносим микрорельеф/блики на чистый цвет выбранной бумаги
    double avgLum = 0;
    for (int y = 0; y < 280; ++y) {
        const QRgb* ln = reinterpret_cast<const QRgb*>(center.constScanLine(y));
        for (int x = 0; x < 280; ++x)
            avgLum += (0.299 * qRed(ln[x]) + 0.587 * qGreen(ln[x]) + 0.114 * qBlue(ln[x]));
    }
    avgLum = std::max(40.0, avgLum / (280.0 * 280.0));

    const bool glossy = (ci == 1 || ci == 6);
    for (int y = 0; y < 280; ++y) {
        const QRgb* src = reinterpret_cast<const QRgb*>(center.constScanLine(y));
        QRgb* dst = reinterpret_cast<QRgb*>(swatch.scanLine(y));
        for (int x = 0; x < 280; ++x) {
            const double lum = 0.299 * qRed(src[x]) + 0.587 * qGreen(src[x]) + 0.114 * qBlue(src[x]);
            const double rel = std::clamp(lum / avgLum, 0.72, 1.35);
            int r = std::clamp(int(baseCol.red() * rel), 0, 255);
            int g = std::clamp(int(baseCol.green() * rel), 0, 255);
            int b = std::clamp(int(baseCol.blue() * rel), 0, 255);
            if (glossy && rel > 1.06) {
                const double gl = std::min(1.0, (rel - 1.06) * 2.4);
                r = int(r * (1.0 - gl * 0.45) + 255 * gl * 0.45);
                g = int(g * (1.0 - gl * 0.45) + 255 * gl * 0.45);
                b = int(b * (1.0 - gl * 0.45) + 255 * gl * 0.45);
            }
            dst[x] = qRgba(r, g, b, 255);
        }
    }
    return swatch;
}

void paintTexturedSheet(QPainter& painter, const QPainterPath& poly, const QImage& paperTex,
                        int ci, double rotationDeg, double shadeLeft, double shadeRight, int shadowAlpha = 55)
{
    const QRectF br = poly.boundingRect();
    if (br.isEmpty())
        return;

    // Мягкая тень под листом бумаги
    if (shadowAlpha > 0) {
        painter.save();
        painter.translate(4, 9);
        painter.fillPath(poly, QColor(30, 22, 24, shadowAlpha));
        painter.restore();
    }

    painter.save();
    painter.setClipPath(poly);

    // Накладываем реальную фототекстуру выбранной бумаги (матовая, глянцевая, калька, тишью, крафт, сатин)
    painter.save();
    painter.translate(br.center());
    painter.rotate(rotationDeg);
    const double s = std::max(br.width(), br.height()) * 1.36;
    painter.drawImage(QRectF(-s / 2.0, -s / 2.0, s, s), paperTex);
    painter.restore();

    // Для глянцевой бумаги добавляем мягкий зеркальный блик вдоль сгиба, для кальки — лёгкую воздушную дымку
    const bool glossy = (ci == 1 || ci == 6);
    const bool translucent = (ci == 2);
    QLinearGradient fold(br.topLeft(), br.topRight());
    fold.setColorAt(0.0, shadeLeft < 1.0 ? QColor(0, 0, 0, int((1.0 - shadeLeft) * 165)) : QColor(255, 255, 255, int((shadeLeft - 1.0) * 120)));
    fold.setColorAt(0.45, QColor(255, 255, 255, glossy ? 88 : (translucent ? 65 : 22)));
    fold.setColorAt(0.55, QColor(255, 255, 255, glossy ? 110 : 16));
    fold.setColorAt(1.0, shadeRight < 1.0 ? QColor(0, 0, 0, int((1.0 - shadeRight) * 165)) : QColor(255, 255, 255, int((shadeRight - 1.0) * 120)));
    painter.fillRect(br, fold);

    painter.restore();

    // Тонкая естественная кромка среза листа (у графитового сатина — сатиновый кант)
    painter.save();
    painter.setPen(QPen(ci == 7 ? QColor(220, 215, 220, 130) : QColor(255, 255, 255, 105), ci == 7 ? 2.0 : 1.1));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(poly);
    painter.restore();
}

QImage renderPaperBouquet(const QList<StemGroup>& heads, const QList<StemGroup>& greens,
                          const QString& arrangement, int colorIndex, int extraSheets)
{
    QImage canvas(kCanvas, kCanvas, QImage::Format_ARGB32);
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Студийный светлый фон стола (как на всех 27 студийных фото)
    QLinearGradient bg(0, 0, 0, kCanvas);
    bg.setColorAt(0.0, QColor("#f2f2f0"));
    bg.setColorAt(0.72, QColor("#ecebe8"));
    bg.setColorAt(1.0, QColor("#e3e2df"));
    painter.fillRect(canvas.rect(), bg);

    // Мягкая тень букета на студийном столе
    {
        QRadialGradient floorSh(QPointF(365, 658), 195);
        floorSh.setColorAt(0.0, QColor(35, 28, 28, 72));
        floorSh.setColorAt(0.55, QColor(35, 28, 28, 28));
        floorSh.setColorAt(1.0, QColor(35, 28, 28, 0));
        painter.save();
        painter.translate(365, 658);
        painter.scale(1.0, 0.24);
        painter.setPen(Qt::NoPen);
        painter.setBrush(floorSh);
        painter.drawEllipse(QPointF(0, 0), 195, 195);
        painter.restore();
    }

    const int ci = std::clamp(colorIndex, 0, int(packColors().size()) - 1);
    const QImage rawPaper = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/pack/photos/paper_%1.jpg").arg(ci));
    const QImage paperTex = preparePaperSwatch(rawPaper, ci);

    // Кончики живых зелёных стеблей, аккуратно выглядывающие снизу из кулька
    {
        painter.save();
        const int stemCnt = 7;
        for (int i = 0; i < stemCnt; ++i) {
            const double t = (i - (stemCnt - 1) / 2.0);
            QPainterPath st;
            st.moveTo(360 + t * 4, 535);
            st.quadTo(360 + t * 7, 600, 360 + t * 11, 668 - std::abs(t) * 4);
            painter.setPen(QPen(QColor(46 + (i % 3) * 8, 84 + (i % 2) * 12, 42), 6.5, Qt::SolidLine, Qt::RoundCap));
            painter.drawPath(st);
        }
        painter.restore();
    }

    // Задние веерные листы флористической упаковки (2 базовых + дополнительные листы)
    const int wings = 3 + std::clamp(extraSheets, 0, 3);
    struct Wing { double x1, y1, x2, y2, rot; };
    static const Wing wingDefs[6] = {
        { 118, 248, 252, 132, -24 },
        { 468, 130, 606, 246,  22 },
        { 225, 108, 495, 106,   4 },
        {  88, 326, 175, 184, -36 },
        { 545, 184, 634, 326,  35 },
        { 295,  88, 435,  90,  -8 },
    };
    for (int w = wings - 1; w >= 0; --w) {
        const Wing& wd = wingDefs[w];
        QPainterPath p;
        p.moveTo(360, 540);
        p.lineTo(wd.x1, wd.y1);
        p.quadTo((wd.x1 + wd.x2) * 0.5, std::min(wd.y1, wd.y2) - 14, wd.x2, wd.y2);
        p.closeSubpath();
        paintTexturedSheet(painter, p, paperTex, ci, wd.rot, 0.86, 0.94, 42);
    }

    // Внутренняя глубокая тень бумажного кулька позади цветов
    {
        QPainterPath inner;
        inner.addEllipse(QPointF(360, 335), 190, 115);
        QRadialGradient ig(QPointF(360, 350), 195);
        ig.setColorAt(0.0, QColor(20, 18, 20, 150));
        ig.setColorAt(1.0, QColor(20, 18, 20, 0));
        painter.fillPath(inner, ig);
    }

    // Зелень и 3D-купол всех выбранных цветов внутри бумажного воротника
    const DomeSpec dome { 360.0, 340.0, 178.0, 96.0, 112.0 };
    drawFoliageBed(painter, greens, dome);

    QHash<QString, QImage> bloomCache;
    const QVector<PlacedBloom> blooms = buildDomeBlooms(heads, arrangement, dome, &bloomCache);
    for (const PlacedBloom& b : blooms)
        stampTransformed(painter, bloomCache.value(b.sprite), b.px, b.py, b.size, b.angle, b.mirror, b.brightness, 95);

    // Передние каскадные фалды корейской упаковки (левый и правый запах кулька + нижняя юбка)
    {
        // Нижняя юбка под перевязью
        QPainterPath skirtL;
        skirtL.moveTo(356, 526);
        skirtL.lineTo(266, 634);
        skirtL.lineTo(364, 650);
        skirtL.lineTo(378, 532);
        skirtL.closeSubpath();
        paintTexturedSheet(painter, skirtL, paperTex, ci, 14, 0.90, 1.02, 48);

        QPainterPath skirtR;
        skirtR.moveTo(356, 526);
        skirtR.lineTo(348, 646);
        skirtR.lineTo(458, 632);
        skirtR.closeSubpath();
        paintTexturedSheet(painter, skirtR, paperTex, ci, -16, 1.04, 0.88, 48);

        // Левый передний отворот вокруг цветов
        QPainterPath lapelL;
        lapelL.moveTo(126, 338);
        lapelL.quadTo(208, 405, 326, 434);
        lapelL.lineTo(372, 536);
        lapelL.lineTo(324, 542);
        lapelL.quadTo(196, 466, 126, 338);
        paintTexturedSheet(painter, lapelL, paperTex, ci, -18, 1.05, 0.88, 55);

        // Правый передний отворот внахлёст
        QPainterPath lapelR;
        lapelR.moveTo(596, 336);
        lapelR.quadTo(506, 408, 378, 442);
        lapelR.lineTo(334, 538);
        lapelR.lineTo(392, 540);
        lapelR.quadTo(524, 468, 596, 336);
        paintTexturedSheet(painter, lapelR, paperTex, ci, 20, 0.88, 1.06, 60);
    }

    // Атласная лента с бантом на перевязи кулька
    {
        const QColor ribBase = (ci == 7) ? QColor("#d9c2c9") : QColor(packColors()[ci].hex).darker(122);
        painter.save();
        // Перевязь
        QPainterPath band;
        band.addRoundedRect(QRectF(324, 523, 72, 20), 8, 8);
        QLinearGradient bgRib(324, 523, 396, 543);
        bgRib.setColorAt(0.0, ribBase.darker(118));
        bgRib.setColorAt(0.5, ribBase.lighter(128));
        bgRib.setColorAt(1.0, ribBase.darker(115));
        painter.fillPath(band, bgRib);

        // Концы ленты вниз
        for (int side : { -1, 1 }) {
            QPainterPath tail;
            tail.moveTo(360 + side * 6, 538);
            tail.quadTo(360 + side * 26, 582, 360 + side * 38, 628);
            tail.lineTo(360 + side * 22, 622);
            tail.quadTo(360 + side * 12, 580, 360, 540);
            painter.fillPath(tail, bgRib);
        }

        // Петли банта
        for (int side : { -1, 1 }) {
            QPainterPath loop;
            loop.moveTo(360, 533);
            loop.cubicTo(360 + side * 52, 504, 360 + side * 56, 558, 360, 537);
            painter.fillPath(loop, bgRib);
        }
        painter.setBrush(ribBase.darker(112));
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(QRectF(351, 524, 18, 18), 6, 6);
        painter.restore();
    }

    return canvas;
}

}  // namespace

QImage renderBouquetPhoto(const QList<StemGroup>& heads,
                          const QList<StemGroup>& greens,
                          const QString& arrangement,
                          const QString& pack,
                          int colorIndex,
                          int extraSheets)
{
    const int ci = std::clamp(colorIndex, 0, int(packColors().size()) - 1);
    if (pack == QLatin1String("paper"))
        return renderPaperBouquet(heads, greens, arrangement, ci, extraSheets);

    // Реальное студийное фото выбранной коробки (box_0..7.jpg) или корзины (basket_0..7.jpg)
    QImage base = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/pack/photos/%1_%2.jpg").arg(pack).arg(ci));
    if (base.isNull())
        return renderPaperBouquet(heads, greens, arrangement, ci, extraSheets);

    QImage canvas = base.scaled(kCanvas, kCanvas, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                        .convertToFormat(QImage::Format_ARGB32);
    const QImage orig = canvas.copy();

    const ContainerGeom g = containerGeom(pack, ci);
    const DomeSpec dome { g.cx * kCanvas, g.cy * kCanvas, g.rx * kCanvas, g.ry * kCanvas, g.domeH * kCanvas };

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 1. Зелёная подушка листьев и выбранная зелень
    drawFoliageBed(painter, greens, dome);

    // 2. Все выбранные покупателем бутоны в 3D-полусфере
    QHash<QString, QImage> bloomCache;
    const QVector<PlacedBloom> blooms = buildDomeBlooms(heads, arrangement, dome, &bloomCache);
    for (const PlacedBloom& b : blooms)
        stampTransformed(painter, bloomCache.value(b.sprite), b.px, b.py, b.size, b.angle, b.mirror, b.brightness, 95);

    // 3. Передний бортик коробки/корзины перекрывает нижнюю часть стеблей и листьев (по всей ширине холста без ступенек)
    if (g.hasFrontMask) {
        const double xL = (g.cx - g.rx) * kCanvas;
        const double xR = (g.cx + g.rx) * kCanvas;
        const double y0 = g.y0 * kCanvas;
        const double y1 = g.y1 * kCanvas;
        const double ym = g.ym * kCanvas;
        const double yc = 2.0 * ym - 0.5 * (y0 + y1);

        QPainterPath frontWall;
        frontWall.moveTo(0, y0);
        frontWall.lineTo(xL, y0);
        frontWall.quadTo((xL + xR) * 0.5, yc, xR, y1);
        frontWall.lineTo(kCanvas, y1);
        frontWall.lineTo(kCanvas, kCanvas);
        frontWall.lineTo(0, kCanvas);
        frontWall.closeSubpath();

        painter.save();
        painter.setClipPath(frontWall);
        painter.drawImage(0, 0, orig);
        painter.restore();

        // Самые ближние цветки мягко нависают лепестками поверх верхней кромки бортика
        for (const PlacedBloom& b : blooms) {
            if (b.dy > 0.62)
                stampTransformed(painter, bloomCache.value(b.sprite), b.px, b.py, b.size * 0.96,
                                 b.angle, b.mirror, b.brightness, 60, QPointF(3, 8));
        }
    }

    // 4. Передняя стойка ручки корзины или деревянного ящика проходит поверх цветов
    if (g.handleMode == 1 || g.handleMode == 2) {
        const bool mirrored = (g.handleMode == 2);
        auto mx = [&](double nx) { return (mirrored ? (1.0 - nx) : nx) * kCanvas; };
        auto my = [&](double ny) { return ny * kCanvas; };

        QPainterPath hPoly;
        hPoly.moveTo(mx(0.484), my(0.112));
        hPoly.lineTo(mx(0.552), my(0.129));
        hPoly.lineTo(mx(0.613), my(0.186));
        hPoly.lineTo(mx(0.660), my(0.275));
        hPoly.lineTo(mx(0.691), my(0.381));
        hPoly.lineTo(mx(0.705), my(0.493));
        hPoly.lineTo(mx(0.705), my(0.562));
        hPoly.lineTo(mx(0.660), my(0.562));
        hPoly.lineTo(mx(0.668), my(0.483));
        hPoly.lineTo(mx(0.661), my(0.386));
        hPoly.lineTo(mx(0.636), my(0.288));
        hPoly.lineTo(mx(0.588), my(0.207));
        hPoly.lineTo(mx(0.529), my(0.158));
        hPoly.lineTo(mx(0.476), my(0.142));
        hPoly.closeSubpath();

        QImage hMask(kCanvas, kCanvas, QImage::Format_ARGB32);
        hMask.fill(Qt::transparent);
        {
            QPainter mp(&hMask);
            mp.setRenderHint(QPainter::Antialiasing, true);
            mp.setClipPath(hPoly);
            mp.drawImage(0, 0, orig);
        }
        // Убираем светлый студийный фон по краям полигона, оставляя только ивовую ручку
        for (int y = int(0.10 * kCanvas); y < int(0.58 * kCanvas); ++y) {
            QRgb* line = reinterpret_cast<QRgb*>(hMask.scanLine(y));
            for (int x = 0; x < kCanvas; ++x) {
                const int a = qAlpha(line[x]);
                if (a == 0)
                    continue;
                const int r = qRed(line[x]);
                const int gr = qGreen(line[x]);
                const int bl = qBlue(line[x]);
                const double lum = (r + gr + bl) / 3.0;
                const int edgeA = std::clamp(std::max((r - bl - 14) * 9, int((218.0 - lum) * 7.0)), 0, 255);
                line[x] = qRgba(r, gr, bl, std::min(a, edgeA));
            }
        }
        painter.drawImage(0, 0, hMask);
    } else if (g.handleMode == 4) {
        // Передняя левая деревянная стойка и верхняя перекладина ручки ящика-кашпо (basket_5)
        QPainterPath wood;
        wood.moveTo(0.212 * kCanvas, 0.268 * kCanvas);
        wood.lineTo(0.762 * kCanvas, 0.158 * kCanvas);
        wood.lineTo(0.760 * kCanvas, 0.255 * kCanvas);
        wood.lineTo(0.268 * kCanvas, 0.342 * kCanvas);
        wood.lineTo(0.278 * kCanvas, 0.775 * kCanvas);
        wood.lineTo(0.220 * kCanvas, 0.760 * kCanvas);
        wood.closeSubpath();

        QImage wMask(kCanvas, kCanvas, QImage::Format_ARGB32);
        wMask.fill(Qt::transparent);
        {
            QPainter mp(&wMask);
            mp.setRenderHint(QPainter::Antialiasing, true);
            mp.setClipPath(wood);
            mp.drawImage(0, 0, orig);
        }
        for (int y = int(0.15 * kCanvas); y < int(0.79 * kCanvas); ++y) {
            QRgb* line = reinterpret_cast<QRgb*>(wMask.scanLine(y));
            for (int x = int(0.20 * kCanvas); x < int(0.78 * kCanvas); ++x) {
                const int a = qAlpha(line[x]);
                if (a == 0)
                    continue;
                const int r = qRed(line[x]);
                const int gr = qGreen(line[x]);
                const int bl = qBlue(line[x]);
                const int chroma = gr - std::min(r, bl);
                const double lum = (r + gr + bl) / 3.0;
                const int edgeA = std::clamp(std::max((chroma - 6) * 14, int((222.0 - lum) * 6.0)), 0, 255);
                line[x] = qRgba(r, gr, bl, std::min(a, edgeA));
            }
        }
        painter.drawImage(0, 0, wMask);
    }

    return canvas;
}

}  // namespace fb
