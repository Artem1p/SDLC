#include "models/BouquetPhoto.h"

#include "core/Flowers.h"
#include "core/Packaging.h"

#include <QColor>
#include <QHash>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QRadialGradient>
#include <QUrl>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace fb {

namespace {

constexpr int kCanvas = 720;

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

// Быстрая мягкая гауссова полутень из альфа-канала реального бутона или ручки
QImage makeSoftShadow(const QImage& item, int alphaStrength, int downscale = 5)
{
    if (item.isNull())
        return {};
    const int sw = std::max(8, item.width() / std::max(2, downscale));
    const int sh = std::max(8, item.height() / std::max(2, downscale));
    QImage small = item.scaled(sw, sh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                       .convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < sh; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(small.scanLine(y));
        for (int x = 0; x < sw; ++x) {
            const int a = (qAlpha(line[x]) * alphaStrength) / 255;
            line[x] = qRgba(20, 14, 14, std::clamp(a, 0, 255));
        }
    }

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
                dst[x] = qRgba(20, 14, 14, sum / 9);
            }
        }
        small = tmp;
    }

    return small.scaled(item.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

// Направленное студийное освещение бутона (свет сверху-слева, мягкая тень снизу-справа)
QImage shadeStudioBloom(const QImage& src, double brightness)
{
    if (src.isNull())
        return {};
    QImage out = src.convertToFormat(QImage::Format_ARGB32);
    const int w = out.width();
    const int h = out.height();
    if (w <= 0 || h <= 0)
        return out;

    for (int y = 0; y < h; ++y) {
        const double ny = double(y) / std::max(1, h - 1);
        QRgb* line = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const int a = qAlpha(line[x]);
            if (a == 0)
                continue;
            const double nx = double(x) / std::max(1, w - 1);
            // Мягкий объём: верхне-левая сторона чуть светлее, нижнее основание в полутени букета
            const double dirLight = 1.05 - 0.10 * ny - 0.04 * nx;
            const double f = brightness * dirLight;
            const int r = std::clamp(int(qRed(line[x]) * f), 0, 255);
            const int g = std::clamp(int(qGreen(line[x]) * f), 0, 255);
            const int b = std::clamp(int(qBlue(line[x]) * f), 0, 255);
            line[x] = qRgba(r, g, b, a);
        }
    }
    return out;
}

bool isStemOrLeafGreen(int r, int g, int b)
{
    // Ярко-салатовые лепестки (например, фисташковая хризантема) — это лепестки, а не стебель
    if (r > 155 && g > 192 && b < 130)
        return false;
    // Любые зелёные и глянцево-бликующие листья/стебли (включая тёмные тени и серо-зелёные блики на листве роз)
    if (g > r + 2 && g > b + 4 && (r + g + b) < 630)
        return true;
    // Очень тёмная тень на нижней стороне зелёного листа (у тёмно-красных лепестков всегда r > g + 8)
    if ((r + g + b) < 135 && g >= r - 2 && g >= b)
        return true;
    return false;
}

// Если у кастомного цветка на диске есть только миниатюра на белом фоне (_t.jpg), аккуратно убираем белый фон
QImage removeWhiteCardBackground(const QImage& raw)
{
    if (raw.isNull())
        return {};
    QImage img = raw.convertToFormat(QImage::Format_ARGB32);
    const int w = img.width();
    const int h = img.height();
    std::vector<uchar> bg(size_t(w) * h, 0);
    std::vector<int> stack;

    auto isNearWhite = [&](int x, int y) {
        const QRgb c = img.pixel(x, y);
        return qRed(c) > 236 && qGreen(c) > 236 && qBlue(c) > 234
               && std::max({ qRed(c), qGreen(c), qBlue(c) }) - std::min({ qRed(c), qGreen(c), qBlue(c) }) < 18;
    };

    for (int x = 0; x < w; ++x) {
        if (isNearWhite(x, 0)) { bg[x] = 1; stack.push_back(x); }
        const int bi = (h - 1) * w + x;
        if (isNearWhite(x, h - 1) && !bg[bi]) { bg[bi] = 1; stack.push_back(bi); }
    }
    for (int y = 0; y < h; ++y) {
        const int li = y * w;
        if (isNearWhite(0, y) && !bg[li]) { bg[li] = 1; stack.push_back(li); }
        const int ri = y * w + (w - 1);
        if (isNearWhite(w - 1, y) && !bg[ri]) { bg[ri] = 1; stack.push_back(ri); }
    }

    while (!stack.empty()) {
        const int cur = stack.back();
        stack.pop_back();
        const int cx = cur % w;
        const int cy = cur / w;
        const int nb[4] = { cx > 0 ? cur - 1 : -1, cx + 1 < w ? cur + 1 : -1,
                            cy > 0 ? cur - w : -1, cy + 1 < h ? cur + w : -1 };
        for (int n : nb) {
            if (n >= 0 && !bg[n] && isNearWhite(n % w, n / w)) {
                bg[n] = 1;
                stack.push_back(n);
            }
        }
    }

    for (int y = 0; y < h; ++y) {
        QRgb* ln = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x = 0; x < w; ++x) {
            if (bg[size_t(y) * w + x])
                ln[x] = qRgba(0, 0, 0, 0);
        }
    }
    return img;
}

// Выделяет ЦЕЛЫЙ бутон реального цветка без обрезки лепестков посередине:
// - у крупных бутонов без длинного стебля (custom_1.png и др.) сохраняет 100% высоты лепестков;
// - у цветов на длинном стебле аккуратно отсекает только нижний зелёный стебель и листья.
QImage extractBloomHead(const QImage& sprite, bool isGreenFoliage = false)
{
    if (sprite.isNull())
        return {};
    const QImage img = sprite.convertToFormat(QImage::Format_ARGB32);
    const int w = img.width();
    const int h = img.height();

    int minX = w, minY = h, maxX = -1, maxY = -1;
    std::vector<int> rowTotalW(h, 0);
    std::vector<int> rowPetalCount(h, 0);
    std::vector<int> rowPetalMinX(h, w);
    std::vector<int> rowPetalMaxX(h, -1);

    for (int y = 0; y < h; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        int tLeft = w, tRight = -1;
        for (int x = 0; x < w; ++x) {
            const int a = qAlpha(line[x]);
            if (a > 24) {
                minX = std::min(minX, x);
                maxX = std::max(maxX, x);
                minY = std::min(minY, y);
                maxY = std::max(maxY, y);
                tLeft = std::min(tLeft, x);
                tRight = std::max(tRight, x);

                if (!isGreenFoliage && !isStemOrLeafGreen(qRed(line[x]), qGreen(line[x]), qBlue(line[x]))) {
                    rowPetalCount[y]++;
                    rowPetalMinX[y] = std::min(rowPetalMinX[y], x);
                    rowPetalMaxX[y] = std::max(rowPetalMaxX[y], x);
                }
            }
        }
        if (tRight >= tLeft)
            rowTotalW[y] = tRight - tLeft + 1;
    }

    if (maxX < minX || maxY < minY)
        return {};

    int peakTotalW = 0;
    int peakPetalCount = 0;
    for (int y = minY; y <= maxY; ++y) {
        peakTotalW = std::max(peakTotalW, rowTotalW[y]);
        peakPetalCount = std::max(peakPetalCount, rowPetalCount[y]);
    }

    int headBottom = maxY;
    if (!isGreenFoliage && peakPetalCount >= 24) {
        // Ищем последнюю строку реальных лепестков перед началом чисто зелёного стебля/листьев
        // (одиночные шипы на стебле шириной <8% игнорируются)
        const int minPetalRow = std::max(8, int(peakPetalCount * 0.08));
        int peakY = minY;
        const int upperLim = minY + int((maxY - minY) * 0.75);
        for (int y = minY; y <= upperLim; ++y) {
            if (rowPetalCount[y] >= peakPetalCount * 0.70) {
                peakY = y;
                break;
            }
        }

        int greenRun = 0;
        int stemStart = -1;
        for (int y = peakY + 6; y <= maxY; ++y) {
            if (rowPetalCount[y] < minPetalRow) {
                if (greenRun == 0)
                    stemStart = y;
                ++greenRun;
                // Даже короткая шейка стебля (4+ пикселя высотой) между бутоном и верхними листьями
                // надёжно отделяет бутон от стебля и широкой листвы ниже
                if (greenRun >= 4) {
                    headBottom = stemStart + 2;
                    break;
                }
            } else {
                greenRun = 0;
                stemStart = -1;
            }
        }
        // Если после основного бутона не было длинного стебля, уточняем по самой нижней строке лепестков
        if (headBottom == maxY) {
            int lastPetalY = peakY;
            for (int y = maxY; y >= peakY; --y) {
                if (rowPetalCount[y] >= std::max(5, int(peakPetalCount * 0.04))) {
                    lastPetalY = y;
                    break;
                }
            }
            headBottom = std::min(maxY, lastPetalY + 4);
        }
    } else {
        // Для зелени или полностью зелёного цветка отсекаем только узкую ножку стебля внизу
        int narrowRun = 0;
        int neckStart = -1;
        for (int y = minY + int((maxY - minY) * 0.35); y <= maxY; ++y) {
            if (rowTotalW[y] < peakTotalW * 0.22) {
                if (narrowRun == 0)
                    neckStart = y;
                if (++narrowRun >= 12) {
                    headBottom = neckStart + 4;
                    break;
                }
            } else {
                narrowRun = 0;
            }
        }
    }

    headBottom = std::clamp(headBottom, std::min(maxY, minY + 60), maxY);

    // Горизонтальные границы берём строго по бутону (без широко торчащих нижних листьев)
    int hMinX = w, hMaxX = -1;
    const bool usePetalBounds = (!isGreenFoliage && peakPetalCount >= 24);
    for (int y = minY; y <= headBottom; ++y) {
        if (usePetalBounds && rowPetalMaxX[y] >= rowPetalMinX[y]) {
            // Небольшой запас 8px по краям чашелистиков
            hMinX = std::min(hMinX, std::max(minX, rowPetalMinX[y] - 8));
            hMaxX = std::max(hMaxX, std::min(maxX, rowPetalMaxX[y] + 8));
        } else if (!usePetalBounds) {
            const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
            for (int x = minX; x <= maxX; ++x) {
                if (qAlpha(line[x]) > 24) {
                    hMinX = std::min(hMinX, x);
                    hMaxX = std::max(hMaxX, x);
                }
            }
        }
    }
    if (hMaxX < hMinX) {
        hMinX = minX;
        hMaxX = maxX;
    }

    QImage head = img.copy(hMinX, minY, hMaxX - hMinX + 1, headBottom - minY + 1);
    const int hh = head.height();
    const int hw = head.width();

    // В нижней половине бутона плавно убираем зелёный кончик стебля/чашелистика,
    // сохраняя естественный округлый контур нижних лепестков БЕЗ плоского горизонтального среза!
    if (!isGreenFoliage && hh > 24) {
        const int stemFadeStart = int(hh * 0.50);
        for (int y = stemFadeStart; y < hh; ++y) {
            const double t = double(hh - 1 - y) / std::max(1, hh - 1 - stemFadeStart);
            QRgb* line = reinterpret_cast<QRgb*>(head.scanLine(y));
            for (int x = 0; x < hw; ++x) {
                const int a = qAlpha(line[x]);
                if (a == 0)
                    continue;
                const int r = qRed(line[x]);
                const int g = qGreen(line[x]);
                const int b = qBlue(line[x]);
                if (isStemOrLeafGreen(r, g, b))
                    line[x] = qRgba(r, g, b, int(a * t * t * 0.25));
            }
        }
    }
    return head;
}

// Фотореалистичный запасной бутон на основе НАСТОЯЩЕГО студийного фото розы (roseRed.png),
// перекрашенного с сохранением всей живой фактуры лепестков (никаких рисованных кружков!)
QImage realPhotoFallbackBloom(const QColor& targetCol)
{
    static QImage baseRedHead;
    if (baseRedHead.isNull()) {
        const QImage raw = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/flowers/roseRed.png"));
        baseRedHead = extractBloomHead(raw, false);
    }
    if (baseRedHead.isNull())
        return {};

    QImage out = baseRedHead.convertToFormat(QImage::Format_ARGB32);
    float th = 0, ts = 0, tv = 0;
    targetCol.getHsvF(&th, &ts, &tv);

    for (int y = 0; y < out.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            const int a = qAlpha(line[x]);
            if (a < 10)
                continue;
            const int r = qRed(line[x]);
            const int g = qGreen(line[x]);
            const int b = qBlue(line[x]);
            if (isStemOrLeafGreen(r, g, b))
                continue;
            // Сохраняем естественные блики и глубокие бархатные тени живых лепестков розы
            const double lum = (0.38 * r + 0.44 * g + 0.18 * b) / 145.0;
            const float newS = std::clamp(ts * float(1.12 - 0.28 * std::min(1.3, lum)), 0.0f, 1.0f);
            const float newV = std::clamp(float(lum) * std::max(0.45f, tv), 0.06f, 1.0f);
            const QColor c = QColor::fromHsvF(th < 0 ? 0.0f : th, newS, newV);
            line[x] = qRgba(c.red(), c.green(), c.blue(), a);
        }
    }
    return out;
}

QImage loadRealBloomHead(const QString& id, bool isGreen = false)
{
    QImage raw = loadAnyImage(spriteUrl(id));
    if (raw.isNull()) {
        // Если полноразмерный PNG ещё докачивается, берём реальную фото-миниатюру цветка
        const QString tUrl = thumbUrl(id);
        if (tUrl != spriteUrl(id))
            raw = removeWhiteCardBackground(loadAnyImage(tUrl));
    }
    QImage head = extractBloomHead(raw, isGreen);
    if (!head.isNull())
        return head;

    FlowerKind fk;
    fk.id = id;
    fk.green = isGreen;
    return realPhotoFallbackBloom(QColor(dotColor(fk)));
}

QImage loadBuiltinRoseLeaves()
{
    static QImage cached;
    if (!cached.isNull())
        return cached;
    const QImage rose = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/flowers/roseRed.png"))
                            .convertToFormat(QImage::Format_ARGB32);
    if (!rose.isNull() && rose.height() >= 560) {
        cached = rose.copy(12, 268, rose.width() - 24, 294);
        for (int y = 0; y < std::min(32, cached.height()); ++y) {
            const double k = double(y) / 32.0;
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
                      double angleDeg, bool mirror, double brightness, int shadowAlpha = 90,
                      QPointF shadowOff = QPointF(4, 10))
{
    if (src.isNull() || targetSize < 8)
        return;
    QImage im = mirror ? src.flipped(Qt::Horizontal) : src;
    im = shadeStudioBloom(im, brightness);

    // Нормируем масштаб по среднему геометрическому диаметру бутона, чтобы и вытянутые бутоны роз,
    // и широкие пионовидные розы имели гармоничный естественный размер без деформации пропорций
    const double geomDiam = std::sqrt(double(std::max(1, im.width())) * double(std::max(1, im.height())));
    const double sc = std::clamp(targetSize / geomDiam, 0.05, 4.0);
    const int tw = std::max(8, qRound(im.width() * sc));
    const int th = std::max(8, qRound(im.height() * sc));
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

QVector<PlacedBloom> buildDomeBlooms(const QList<StemGroup>& heads, const QString& arrangement,
                                     const DomeSpec& d, QHash<QString, QImage>* bloomCache)
{
    QVector<PlacedBloom> result;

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

    // Крупные пышные бутоны с естественным взаимным перекрытием лепестков (без тёмных просветов между цветами,
    // как на эталонном студийном фото 15 красных роз в корзине)
    const double sizeRatio = flowerDots == 1  ? 1.32
                           : flowerDots <= 3  ? 1.15
                           : flowerDots <= 5  ? 1.05
                           : flowerDots <= 9  ? 0.98
                           : flowerDots <= 15 ? 0.90
                           : flowerDots <= 25 ? 0.78
                           : 0.68;
    const double baseBloomSize = d.rx * sizeRatio;

    int idx = 0;
    for (const Dot& dt : dots) {
        if (dt.green)
            continue;
        if (!bloomCache->contains(dt.sprite))
            bloomCache->insert(dt.sprite, loadRealBloomHead(dt.sprite, false));

        const double dx = std::clamp((dt.x - 100.0) / 68.0, -1.0, 1.0);
        const double dy = std::clamp((dt.y - 100.0) / 68.0, -1.0, 1.0);
        const double r2 = std::min(1.0, dx * dx + dy * dy);

        // Реалистичный объёмный купол букета: макушка приподнята, а нижний ряд утоплен внутрь горловины
        // позади переднего бортика корзины/коробки/бумажного воротника
        const double domeLift = (1.0 - r2) * d.domeH * 0.66 + std::max(0.0, -dy) * d.domeH * 0.28;
        const double jx = ((idx * 37) % 9 - 4) * (d.rx * 0.012);
        const double jy = ((idx * 53) % 7 - 3) * (d.ry * 0.018);
        const double px = d.cx + dx * d.rx * 0.80 + jx;
        const double py = d.cy + dy * (d.ry * 0.88 + d.domeH * 0.12) - domeLift + jy;

        const double depthT = (dy + 1.0) * 0.5;
        const double naturalVar = 0.95 + ((idx * 19) % 11) * 0.01;
        const double perspScale = (0.90 + 0.16 * depthT) * naturalVar;
        const double brightness = 0.88 + 0.14 * depthT - 0.04 * r2;
        const double angle = dx * 21.0 + ((idx * 29) % 15 - 7);

        result.push_back({ dt.sprite, dx, dy, px, py, baseBloomSize * perspScale, angle, brightness, (idx % 2) == 1 });
        ++idx;
    }

    // Укладываем от задней стенки к переднему бортику
    std::stable_sort(result.begin(), result.end(), [](const PlacedBloom& a, const PlacedBloom& b) {
        return a.dy < b.dy;
    });
    return result;
}

void drawPhotographicFoliageAndUnderlayer(QPainter& painter,
                                          const QList<StemGroup>& greens,
                                          const QVector<PlacedBloom>& blooms,
                                          const QHash<QString, QImage>& bloomCache,
                                          const DomeSpec& d,
                                          bool isPaper)
{
    const QImage roseLeaves = loadBuiltinRoseLeaves();

    // 1. Внутренняя подушка из настоящих тёмно-зелёных листьев розы (НИКАКИХ рисованных овалов!)
    if (!roseLeaves.isNull()) {
        // Внутренний слой глубокой листвы на дне горловины
        for (int i = 0; i < 6; ++i) {
            const double a = qDegreesToRadians(-160.0 + i * 60.0);
            const double lx = d.cx + std::cos(a) * d.rx * 0.45;
            const double ly = d.cy + std::sin(a) * d.ry * 0.45 - d.domeH * 0.05;
            stampTransformed(painter, roseLeaves, lx, ly, d.rx * 0.82, std::cos(a) * 28.0,
                             (i % 2) == 0, 0.50, 0);
        }
        // Аккуратные кончики живых листьев по внешнему краю букета
        const double leafReach = isPaper ? 0.82 : 0.90;
        const double leafScale = isPaper ? 0.66 : 0.78;
        const double angles[] = { -156, -126, -90, -54, -24, 162, 18 };
        for (int i = 0; i < 7; ++i) {
            const double rad = qDegreesToRadians(angles[i]);
            const double lx = d.cx + std::cos(rad) * d.rx * leafReach;
            const double ly = d.cy + std::sin(rad) * d.ry * 0.84 - d.domeH * 0.14;
            stampTransformed(painter, roseLeaves, lx, ly, d.rx * leafScale, std::cos(rad) * 34.0,
                             (i % 2) == 1, 0.78, 55);
        }
    }

    // 2. Теневой нижний ярус бутонов в глубине букета (закрывает любые микропросветы живыми лепестками)
    if (blooms.size() >= 4) {
        for (int i = 0; i < blooms.size(); i += 2) {
            const PlacedBloom& b = blooms[i];
            const double ux = d.cx + (b.px - d.cx) * 0.76;
            const double uy = d.cy + (b.py - d.cy) * 0.78 + d.ry * 0.10;
            stampTransformed(painter, bloomCache.value(b.sprite), ux, uy, b.size * 0.92,
                             -b.angle * 0.6, !b.mirror, 0.60, 0);
        }
    }

    // 3. Дополнительная зелень покупателя (эвкалипт, гипсофила и др.)
    int gIdx = 0;
    for (const StemGroup& g : greens) {
        if (g.count <= 0)
            continue;
        QImage spr = loadRealBloomHead(g.sprite, true);
        if (spr.isNull())
            spr = loadBuiltinEuca();
        if (spr.isNull())
            continue;
        const int branches = std::clamp(g.count * 2, 2, 10);
        for (int k = 0; k < branches; ++k) {
            const double a = qDegreesToRadians(-162.0 + (144.0 * k) / std::max(1, branches - 1) + gIdx * 12.0);
            const double gx = d.cx + std::cos(a) * d.rx * (isPaper ? 0.90 : 0.98);
            const double gy = d.cy + std::sin(a) * d.ry * 0.90 - d.domeH * 0.24;
            stampTransformed(painter, spr, gx, gy, d.rx * 0.64, std::cos(a) * 40.0, (k % 2) == 1, 0.92, 50);
        }
        ++gIdx;
    }
}

// Вырезает реальный элемент переднего плана (ручку корзины, планку ящика) из студийного фото с мягкой тенью
void compositeForegroundPath(QPainter& painter, const QImage& orig, const QPainterPath& clipPath,
                             int shadowAlpha = 52, QPointF shadowOff = QPointF(3, 7))
{
    QImage layer(kCanvas, kCanvas, QImage::Format_ARGB32);
    layer.fill(Qt::transparent);
    {
        QPainter lp(&layer);
        lp.setRenderHint(QPainter::Antialiasing, true);
        lp.setClipPath(clipPath);
        lp.drawImage(0, 0, orig);
    }
    if (shadowAlpha > 0) {
        const QImage sh = makeSoftShadow(layer, shadowAlpha, 6);
        painter.drawImage(shadowOff, sh);
    }
    painter.drawImage(0, 0, layer);
}

QPainterPath makeStrokedPolyline(const QVector<QPointF>& normPts, double normWidth, bool mirrorX = false)
{
    if (normPts.size() < 2)
        return {};
    auto pt = [&](int i) {
        const double nx = mirrorX ? (1.0 - normPts[i].x()) : normPts[i].x();
        return QPointF(nx * kCanvas, normPts[i].y() * kCanvas);
    };
    QPainterPath center;
    center.moveTo(pt(0));
    for (int i = 1; i < normPts.size() - 1; ++i) {
        const QPointF mid = (pt(i) + pt(i + 1)) * 0.5;
        center.quadTo(pt(i), mid);
    }
    center.lineTo(pt(normPts.size() - 1));

    QPainterPathStroker stroker;
    stroker.setWidth(normWidth * kCanvas);
    stroker.setCapStyle(Qt::RoundCap);
    stroker.setJoinStyle(Qt::RoundJoin);
    return stroker.createStroke(center);
}

// Точная калибровка горловины, передней стенки, прислонённой крышки и ручек для всех 24 студийных фото
struct SceneMasks {
    DomeSpec dome;
    QPainterPath frontWall;      // Передний бортик упаковки + прислонённая сбоку крышка (цветы СТРОГО внутри!)
    QPainterPath handleOverlay;  // Передняя дуга ручки корзины / перекладина ящика поверх задних цветов
    bool hasHandle = false;
};

SceneMasks buildPaperScene(int extraSheets)
{
    SceneMasks s;
    const double widen = std::clamp(extraSheets, 0, 3) * 0.006;
    s.dome = { 0.500 * kCanvas, 0.358 * kCanvas, (0.196 + widen) * kCanvas, 0.092 * kCanvas, 0.142 * kCanvas };

    auto P = [](double x, double y) { return QPointF(x * kCanvas, y * kCanvas); };
    // Два передних закрученных отворота реального бумажного кулька + перевязь с атласным бантом
    s.frontWall.moveTo(P(0.000, 0.355));
    s.frontWall.lineTo(P(0.285, 0.355));
    s.frontWall.quadTo(P(0.348, 0.380), P(0.430, 0.388));
    s.frontWall.lineTo(P(0.496, 0.514));
    s.frontWall.lineTo(P(0.546, 0.378));
    s.frontWall.quadTo(P(0.630, 0.378), P(0.718, 0.343));
    s.frontWall.lineTo(P(1.000, 0.343));
    s.frontWall.lineTo(P(1.000, 1.000));
    s.frontWall.lineTo(P(0.000, 1.000));
    s.frontWall.closeSubpath();
    return s;
}

SceneMasks buildBoxScene(int idx)
{
    SceneMasks s;
    auto makeMirroredHatbox0 = [&](bool mirrorX) {
        auto X = [&](double x) { return (mirrorX ? (1.0 - x) : x) * kCanvas; };
        auto Y = [&](double y) { return y * kCanvas; };
        const double cx = mirrorX ? (1.0 - 0.365) : 0.365;
        s.dome = { cx * kCanvas, 0.322 * kCanvas, 0.215 * kCanvas, 0.075 * kCanvas, 0.145 * kCanvas };

        // Передняя стенка шляпной коробки + прислонённая сбоку открытая крышка
        const double ym = 0.404 * kCanvas;
        const double yL = 0.315 * kCanvas;
        const double yR = 0.372 * kCanvas;
        const double yc = 2.0 * ym - 0.5 * (yL + yR);

        if (!mirrorX) {
            s.frontWall.moveTo(0, yL);
            s.frontWall.lineTo(X(0.125), yL);
            s.frontWall.quadTo(X(0.355), yc, X(0.556), yR);
            s.frontWall.lineTo(X(0.588), Y(0.310));
            s.frontWall.quadTo(X(0.655), Y(0.274), X(0.745), Y(0.286));
            s.frontWall.lineTo(kCanvas, Y(0.286));
            s.frontWall.lineTo(kCanvas, kCanvas);
            s.frontWall.lineTo(0, kCanvas);
        } else {
            s.frontWall.moveTo(0, Y(0.286));
            s.frontWall.lineTo(X(0.745), Y(0.286));
            s.frontWall.quadTo(X(0.655), Y(0.274), X(0.588), Y(0.310));
            s.frontWall.lineTo(X(0.556), yR);
            s.frontWall.quadTo(X(0.355), yc, X(0.125), yL);
            s.frontWall.lineTo(kCanvas, yL);
            s.frontWall.lineTo(kCanvas, kCanvas);
            s.frontWall.lineTo(0, kCanvas);
        }
        s.frontWall.closeSubpath();
    };

    auto makeMirroredHatbox3 = [&](bool mirrorX) {
        // mirrorX=false -> box_3 (крышка слева, открытая коробка справа); mirrorX=true -> box_5 (коробка слева, крышка справа)
        auto X = [&](double x) { return (mirrorX ? (1.0 - x) : x) * kCanvas; };
        auto Y = [&](double y) { return y * kCanvas; };
        const double cx = mirrorX ? (1.0 - 0.608) : 0.608;
        s.dome = { cx * kCanvas, 0.428 * kCanvas, 0.208 * kCanvas, 0.092 * kCanvas, 0.142 * kCanvas };

        const double yInner = 0.484 * kCanvas;
        const double yOuter = 0.425 * kCanvas;
        const double ym = 0.538 * kCanvas;
        const double yc = 2.0 * ym - 0.5 * (yInner + yOuter);

        if (!mirrorX) {
            s.frontWall.moveTo(0, Y(0.260));
            s.frontWall.lineTo(X(0.402), Y(0.260));
            s.frontWall.lineTo(X(0.452), Y(0.335));
            s.frontWall.lineTo(X(0.370), yInner);
            s.frontWall.quadTo(X(0.605), yc, X(0.845), yOuter);
            s.frontWall.lineTo(kCanvas, yOuter);
            s.frontWall.lineTo(kCanvas, kCanvas);
            s.frontWall.lineTo(0, kCanvas);
        } else {
            s.frontWall.moveTo(0, yOuter);
            s.frontWall.lineTo(X(0.845), yOuter);
            s.frontWall.quadTo(X(0.605), yc, X(0.370), yInner);
            s.frontWall.lineTo(X(0.452), Y(0.335));
            s.frontWall.lineTo(X(0.402), Y(0.260));
            s.frontWall.lineTo(kCanvas, Y(0.260));
            s.frontWall.lineTo(kCanvas, kCanvas);
            s.frontWall.lineTo(0, kCanvas);
        }
        s.frontWall.closeSubpath();
    };

    auto P = [](double x, double y) { return QPointF(x * kCanvas, y * kCanvas); };

    switch (std::clamp(idx, 0, 7)) {
    case 0: // Пудровая шляпная (открытая, крышка справа)
        makeMirroredHatbox0(false);
        break;
    case 7: // Графитовая шляпная (открытая, крышка слева)
        makeMirroredHatbox0(true);
        break;
    case 1: // Розовый бархат (ОТКРЫТАЯ высокая бархатная коробка со снятой крышкой справа)
    case 6: // Голубой велюр (ОТКРЫТАЯ высокая велюровая коробка со снятой крышкой справа)
    {
        s.dome = { 0.398 * kCanvas, 0.270 * kCanvas, 0.226 * kCanvas, 0.062 * kCanvas, 0.142 * kCanvas };
        const double y0 = 0.262 * kCanvas;
        const double ym = 0.330 * kCanvas;
        const double yc = 2.0 * ym - y0;
        s.frontWall.moveTo(0, y0);
        s.frontWall.lineTo(0.148 * kCanvas, y0);
        s.frontWall.quadTo(0.398 * kCanvas, yc, 0.650 * kCanvas, y0);
        s.frontWall.lineTo(0.650 * kCanvas, 0.382 * kCanvas);
        s.frontWall.quadTo(0.715 * kCanvas, 0.358 * kCanvas, 0.785 * kCanvas, 0.368 * kCanvas);
        s.frontWall.lineTo(kCanvas, 0.368 * kCanvas);
        s.frontWall.lineTo(kCanvas, kCanvas);
        s.frontWall.lineTo(0, kCanvas);
        s.frontWall.closeSubpath();
        break;
    }
    case 2: // Белая квадратная коробка (прямые грани открытого куба)
        s.dome = { 0.392 * kCanvas, 0.392 * kCanvas, 0.238 * kCanvas, 0.110 * kCanvas, 0.142 * kCanvas };
        s.frontWall.moveTo(P(0.000, 0.445));
        s.frontWall.lineTo(P(0.058, 0.445));
        s.frontWall.lineTo(P(0.555, 0.568));
        s.frontWall.lineTo(P(0.718, 0.318));
        s.frontWall.lineTo(P(1.000, 0.318));
        s.frontWall.lineTo(P(1.000, 1.000));
        s.frontWall.lineTo(P(0.000, 1.000));
        s.frontWall.closeSubpath();
        break;
    case 3: // Крафтовая шляпная
        makeMirroredHatbox3(false);
        break;
    case 5: // Мятная шляпная
        makeMirroredHatbox3(true);
        break;
    case 4: // Лавандовая сумочка-трапеция + передняя верёвочная ручка
        s.dome = { 0.502 * kCanvas, 0.342 * kCanvas, 0.242 * kCanvas, 0.074 * kCanvas, 0.138 * kCanvas };
        s.frontWall.moveTo(P(0.000, 0.320));
        s.frontWall.lineTo(P(0.148, 0.320));
        s.frontWall.lineTo(P(0.422, 0.432));
        s.frontWall.lineTo(P(0.862, 0.344));
        s.frontWall.lineTo(P(1.000, 0.344));
        s.frontWall.lineTo(P(1.000, 1.000));
        s.frontWall.lineTo(P(0.000, 1.000));
        s.frontWall.closeSubpath();

        s.hasHandle = true;
        s.handleOverlay = makeStrokedPolyline({
            QPointF(0.206, 0.365), QPointF(0.199, 0.320), QPointF(0.202, 0.280),
            QPointF(0.208, 0.250), QPointF(0.218, 0.220), QPointF(0.231, 0.200),
            QPointF(0.244, 0.192), QPointF(0.258, 0.202), QPointF(0.275, 0.220),
            QPointF(0.287, 0.250), QPointF(0.294, 0.280), QPointF(0.301, 0.320),
            QPointF(0.306, 0.360), QPointF(0.312, 0.400), QPointF(0.328, 0.440)
        }, 0.013, false);
        break;
    }
    return s;
}

SceneMasks buildBasketScene(int idx)
{
    SceneMasks s;
    auto P = [](double x, double y) { return QPointF(x * kCanvas, y * kCanvas); };
    auto setCurvedRim = [&](double xL, double yL, double ym, double xR, double yR) {
        const double yc = 2.0 * (ym * kCanvas) - 0.5 * ((yL + yR) * kCanvas);
        s.frontWall.moveTo(0, yL * kCanvas);
        s.frontWall.lineTo(xL * kCanvas, yL * kCanvas);
        s.frontWall.quadTo(0.5 * (xL + xR) * kCanvas, yc, xR * kCanvas, yR * kCanvas);
        s.frontWall.lineTo(kCanvas, yR * kCanvas);
        s.frontWall.lineTo(kCanvas, kCanvas);
        s.frontWall.lineTo(0, kCanvas);
        s.frontWall.closeSubpath();
    };

    switch (std::clamp(idx, 0, 7)) {
    case 0: // Пудровое лукошко с плетёной ручкой-дугой
    case 7: // Графитовая лоза (зеркальная копия basket_0)
    {
        const bool mir = (idx == 7);
        s.dome = { 0.500 * kCanvas, 0.485 * kCanvas, 0.282 * kCanvas, 0.114 * kCanvas, 0.152 * kCanvas };
        setCurvedRim(0.176, mir ? 0.476 : 0.495, 0.616, 0.824, mir ? 0.495 : 0.476);
        s.hasHandle = true;
        // Передняя стойка и верхняя дуга плетёной ручки (задняя стойка естественно уходит ЗА дальние цветы)
        s.handleOverlay = makeStrokedPolyline({
            QPointF(0.245, 0.555), QPointF(0.262, 0.460), QPointF(0.288, 0.370),
            QPointF(0.312, 0.315), QPointF(0.337, 0.280), QPointF(0.369, 0.240),
            QPointF(0.414, 0.200), QPointF(0.468, 0.168), QPointF(0.548, 0.148),
            QPointF(0.615, 0.165), QPointF(0.660, 0.195)
        }, 0.036, mir);
        break;
    }
    case 1: // Розовый ротанг с боковыми ушками-ручками
    case 6: // Голубая плетёная (зеркальная копия basket_1)
    {
        const bool mir = (idx == 6);
        s.dome = { 0.500 * kCanvas, 0.415 * kCanvas, 0.305 * kCanvas, 0.126 * kCanvas, 0.150 * kCanvas };
        if (!mir) {
            // Переднее левое плетёное ушко-ручка + передний бортик ротанговой корзины
            s.frontWall.moveTo(P(0.000, 0.330));
            s.frontWall.lineTo(P(0.158, 0.330));
            s.frontWall.lineTo(P(0.242, 0.504));
            s.frontWall.quadTo(P(0.535, 0.635), P(0.862, 0.385));
            s.frontWall.lineTo(P(1.000, 0.385));
            s.frontWall.lineTo(P(1.000, 1.000));
            s.frontWall.lineTo(P(0.000, 1.000));
        } else {
            s.frontWall.moveTo(P(0.000, 0.385));
            s.frontWall.lineTo(P(0.138, 0.385));
            s.frontWall.quadTo(P(0.465, 0.635), P(0.758, 0.504));
            s.frontWall.lineTo(P(0.842, 0.330));
            s.frontWall.lineTo(P(1.000, 0.330));
            s.frontWall.lineTo(P(1.000, 1.000));
            s.frontWall.lineTo(P(0.000, 1.000));
        }
        s.frontWall.closeSubpath();
        break;
    }
    case 2: // Белёная лоза с высокой белой ручкой
    case 3: // Натуральная ива с высокой ивовой ручкой (зеркальная копия basket_2)
    {
        const bool mir = (idx == 3);
        s.dome = { 0.500 * kCanvas, 0.482 * kCanvas, 0.315 * kCanvas, 0.114 * kCanvas, 0.155 * kCanvas };
        setCurvedRim(0.124, mir ? 0.490 : 0.484, 0.618, 0.876, mir ? 0.484 : 0.490);
        s.hasHandle = true;
        s.handleOverlay = makeStrokedPolyline({
            QPointF(0.294, 0.558), QPointF(0.302, 0.470), QPointF(0.315, 0.390),
            QPointF(0.329, 0.320), QPointF(0.346, 0.280), QPointF(0.368, 0.240),
            QPointF(0.401, 0.200), QPointF(0.442, 0.166), QPointF(0.524, 0.134),
            QPointF(0.585, 0.150), QPointF(0.622, 0.182)
        }, 0.036, mir);
        break;
    }
    case 4: // Лавандовое плетёное кашпо без ручки
        s.dome = { 0.500 * kCanvas, 0.338 * kCanvas, 0.312 * kCanvas, 0.094 * kCanvas, 0.148 * kCanvas };
        setCurvedRim(0.134, 0.336, 0.436, 0.866, 0.336);
        break;
    case 5: // Мятный деревянный ящик с передней стойкой и фигурной деревянной ручкой
        s.dome = { 0.495 * kCanvas, 0.468 * kCanvas, 0.262 * kCanvas, 0.102 * kCanvas, 0.142 * kCanvas };
        s.frontWall.moveTo(P(0.000, 0.432));
        s.frontWall.lineTo(P(0.132, 0.432));
        s.frontWall.lineTo(P(0.395, 0.598));
        s.frontWall.lineTo(P(0.868, 0.455));
        s.frontWall.lineTo(P(1.000, 0.455));
        s.frontWall.lineTo(P(1.000, 1.000));
        s.frontWall.lineTo(P(0.000, 1.000));
        s.frontWall.closeSubpath();

        s.hasHandle = true;
        // Передняя вертикальная стойка
        s.handleOverlay.moveTo(P(0.214, 0.268));
        s.handleOverlay.lineTo(P(0.262, 0.282));
        s.handleOverlay.lineTo(P(0.276, 0.545));
        s.handleOverlay.lineTo(P(0.222, 0.505));
        s.handleOverlay.closeSubpath();
        // Верхняя деревянная перекладина ручки
        {
            QPainterPath bar;
            bar.moveTo(P(0.214, 0.268));
            bar.lineTo(P(0.335, 0.242));
            bar.quadTo(P(0.470, 0.168), P(0.578, 0.165));
            bar.lineTo(P(0.735, 0.176));
            bar.lineTo(P(0.734, 0.222));
            bar.lineTo(P(0.655, 0.236));
            bar.quadTo(P(0.555, 0.208), P(0.438, 0.248));
            bar.lineTo(P(0.340, 0.310));
            bar.lineTo(P(0.260, 0.332));
            bar.closeSubpath();
            s.handleOverlay = s.handleOverlay.united(bar);
        }
        break;
    }
    return s;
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
    const bool isPaper = (pack == QLatin1String("paper"));
    const QString photoRes = isPaper
        ? QStringLiteral(":/qt/qml/FlowerBox/resources/pack/photos/paper_cone_%1.jpg").arg(ci)
        : QStringLiteral(":/qt/qml/FlowerBox/resources/pack/photos/%1_%2.jpg").arg(pack).arg(ci);

    QImage base = QImage(photoRes);
    if (base.isNull())
        base = QImage(QStringLiteral(":/qt/qml/FlowerBox/resources/pack/photos/basket_3.jpg"));
    if (base.isNull()) {
        base = QImage(kCanvas, kCanvas, QImage::Format_ARGB32);
        base.fill(QColor("#ecebe8"));
    }

    QImage canvas = base.scaled(kCanvas, kCanvas, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                        .convertToFormat(QImage::Format_ARGB32);
    const QImage orig = canvas.copy();

    const SceneMasks scene = isPaper
        ? buildPaperScene(extraSheets)
        : (pack == QLatin1String("box") ? buildBoxScene(ci) : buildBasketScene(ci));

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 1. Рассчитываем 3D-положение и кэш реальных бутонов всех выбранных покупателем цветов
    QHash<QString, QImage> bloomCache;
    const QVector<PlacedBloom> blooms = buildDomeBlooms(heads, arrangement, scene.dome, &bloomCache);

    // 2. Живая листва и глубокий теневой подслой лепестков внутри упаковки
    drawPhotographicFoliageAndUnderlayer(painter, greens, blooms, bloomCache, scene.dome, isPaper);

    // 3. Основной пышный 3D-купол из настоящих фотографий цветов
    for (const PlacedBloom& b : blooms)
        stampTransformed(painter, bloomCache.value(b.sprite), b.px, b.py, b.size, b.angle, b.mirror, b.brightness, 88);

    // 4. Передняя стенка коробки/корзины/бумажного кулька и прислонённая крышка строго ПЕРЕКРЫВАЮТ низ цветов
    // (ни один цветок не рисуется поверх передней стенки корзины или поверх закрытой крышки!)
    if (!scene.frontWall.isEmpty()) {
        painter.save();
        painter.setClipPath(scene.frontWall);
        painter.drawImage(0, 0, orig);
        painter.restore();
    }

    // 6. Передняя дуга ручки корзины или перекладина ящика проходит ПОВЕРХ цветов с естественной мягкой тенью
    if (scene.hasHandle && !scene.handleOverlay.isEmpty())
        compositeForegroundPath(painter, orig, scene.handleOverlay, 52, QPointF(3, 7));

    return canvas;
}

}  // namespace fb
