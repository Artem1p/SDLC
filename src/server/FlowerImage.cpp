#include "server/FlowerImage.h"

#include <QColor>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <vector>

namespace fb {

namespace {

using Mask = std::vector<uchar>;

// ---------- модель фона: гладкая поверхность второго порядка на каждый канал ----------

struct Sample {
    double x, y;
    QRgb color;
};

struct Model {
    double c[3][6] = {};
};

void terms(double x, double y, double t[6])
{
    t[0] = 1; t[1] = x; t[2] = y; t[3] = x * x; t[4] = x * y; t[5] = y * y;
}

int channel(QRgb c, int k)
{
    return k == 0 ? qRed(c) : k == 1 ? qGreen(c) : qBlue(c);
}

void eval(const Model& m, double x, double y, double out[3])
{
    double t[6];
    terms(x, y, t);
    for (int k = 0; k < 3; ++k) {
        out[k] = 0;
        for (int i = 0; i < 6; ++i)
            out[k] += m.c[k][i] * t[i];
    }
}

// наибольшее отличие точки от фона по каналам
int distance(QRgb c, const double bg[3])
{
    int d = 0;
    for (int k = 0; k < 3; ++k)
        d = std::max(d, int(std::abs(channel(c, k) - bg[k])));
    return d;
}

// метод наименьших квадратов; keep — какие точки учитывать (nullptr — все)
Model fit(const std::vector<Sample>& samples, const std::vector<char>* keep)
{
    Model m;
    for (int k = 0; k < 3; ++k) {
        double a[6][7] = {};
        for (size_t n = 0; n < samples.size(); ++n) {
            if (keep && !(*keep)[n])
                continue;
            double t[6];
            terms(samples[n].x, samples[n].y, t);
            const double v = channel(samples[n].color, k);
            for (int i = 0; i < 6; ++i) {
                for (int j = 0; j < 6; ++j)
                    a[i][j] += t[i] * t[j];
                a[i][6] += t[i] * v;
            }
        }
        for (int i = 0; i < 6; ++i) {
            int p = i;
            for (int r = i + 1; r < 6; ++r)
                if (std::abs(a[r][i]) > std::abs(a[p][i]))
                    p = r;
            for (int j = 0; j < 7; ++j)
                std::swap(a[i][j], a[p][j]);
            if (std::abs(a[i][i]) < 1e-9)
                continue;
            for (int r = 0; r < 6; ++r) {
                if (r == i)
                    continue;
                const double f = a[r][i] / a[i][i];
                for (int j = i; j < 7; ++j)
                    a[r][j] -= f * a[i][j];
            }
        }
        for (int i = 0; i < 6; ++i)
            m.c[k][i] = std::abs(a[i][i]) < 1e-9 ? 0 : a[i][6] / a[i][i];
    }
    return m;
}

Model backgroundModel(const QImage& img, int tolerance)
{
    const int w = img.width(), h = img.height();
    // сначала по рамке кадра: там почти всегда только фон
    std::vector<Sample> samples;
    for (int y = 0; y < h; y += 4)
        for (int x = 0; x < w; x += 4)
            if (x < w * 0.04 || x > w * 0.96 || y < h * 0.03 || y > h * 0.97)
                samples.push_back({ double(x) / w, double(y) / h, img.pixel(x, y) });
    Model m = fit(samples, nullptr);
    // стебель, уходящий за край кадра, — не фон: выбрасываем такие точки и считаем заново
    for (int pass = 0; pass < 2; ++pass) {
        std::vector<char> keep(samples.size());
        for (size_t n = 0; n < samples.size(); ++n) {
            double bg[3];
            eval(m, samples[n].x, samples[n].y, bg);
            keep[n] = distance(samples[n].color, bg) <= tolerance * 2;
        }
        m = fit(samples, &keep);
    }
    // затем по всему, что похоже на фон, — так учитывается перепад света в середине кадра
    for (int pass = 0; pass < 2; ++pass) {
        samples.clear();
        for (int y = 0; y < h; y += 8)
            for (int x = 0; x < w; x += 8) {
                double bg[3];
                eval(m, double(x) / w, double(y) / h, bg);
                if (distance(img.pixel(x, y), bg) <= tolerance)
                    samples.push_back({ double(x) / w, double(y) / h, img.pixel(x, y) });
            }
        if (samples.size() < 50)
            break;
        m = fit(samples, nullptr);
    }
    return m;
}

// ---------- маска ----------

// связные области со значением value; each(точки области, касается ли края кадра)
template <typename F>
void components(const Mask& mask, int w, int h, uchar value, F each)
{
    std::vector<char> seen(mask.size(), 0);
    std::vector<int> stack, area;
    for (int start = 0; start < int(mask.size()); ++start) {
        if (seen[start] || mask[start] != value)
            continue;
        area.clear();
        bool border = false;
        stack.push_back(start);
        seen[start] = 1;
        while (!stack.empty()) {
            const int i = stack.back();
            stack.pop_back();
            area.push_back(i);
            const int x = i % w, y = i / w;
            border |= x == 0 || y == 0 || x == w - 1 || y == h - 1;
            const int next[4] = { x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, y > 0 ? i - w : -1, y < h - 1 ? i + w : -1 };
            for (int n : next)
                if (n >= 0 && !seen[n] && mask[n] == value) {
                    seen[n] = 1;
                    stack.push_back(n);
                }
        }
        each(area, border);
    }
}

Mask flowerMask(const QImage& img, int tolerance)
{
    const int w = img.width(), h = img.height();
    const Model model = backgroundModel(img, tolerance);

    // Если фон на краях кадра идеально однородный (студийный цифровой белый #ffffff с шумом <= 2),
    // уменьшаем порог до 6, чтобы светлые лепестки белых роз и лилий (RGB 238..248) не «съедались» как фон
    std::vector<int> borderDiffs;
    for (int y = 0; y < h; y += 6) {
        for (int x = 0; x < w; x += 6) {
            if (x < w * 0.03 || x > w * 0.97 || y < h * 0.03 || y > h * 0.97) {
                double bg[3];
                eval(model, double(x) / w, double(y) / h, bg);
                borderDiffs.push_back(distance(img.pixel(x, y), bg));
            }
        }
    }
    int effTol = tolerance;
    if (!borderDiffs.empty()) {
        std::nth_element(borderDiffs.begin(), borderDiffs.begin() + borderDiffs.size() * 9 / 10, borderDiffs.end());
        const int p90 = borderDiffs[borderDiffs.size() * 9 / 10];
        if (p90 <= 2)
            effTol = std::min(tolerance, 6);
    }

    const int shadow = std::min(70, effTol * 3);
    Mask mask(size_t(w) * h);
    for (int y = 0; y < h; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            double bg[3];
            eval(model, double(x) / w, double(y) / h, bg);
            const QRgb c = line[x];
            bool back = distance(c, bg) <= effTol;
            if (!back) {
                // тень на фоне: темнее фона, но того же оттенка
                const double v[3] = { double(qRed(c)), double(qGreen(c)), double(qBlue(c)) };
                const double darker = (bg[0] + bg[1] + bg[2] - v[0] - v[1] - v[2]) / 3;
                if (darker > 0 && darker <= shadow) {
                    const double sv = v[0] + v[1] + v[2] + 1, sb = bg[0] + bg[1] + bg[2] + 1;
                    double tint = 0;
                    for (int k = 0; k < 3; ++k)
                        tint = std::max(tint, std::abs(v[k] / sv - bg[k] / sb));
                    back = tint < 0.02;
                }
            }
            mask[size_t(y) * w + x] = back ? 0 : 255;
        }
    }

    // цветок — самая большая область и всё, что сравнимо с ней (ветки кустовой розы); мелкий мусор убираем
    size_t best = 0;
    components(mask, w, h, 255, [&](const std::vector<int>& area, bool) { best = std::max(best, area.size()); });
    const size_t keep = std::max(best / 20, mask.size() / 3000);
    components(mask, w, h, 255, [&](const std::vector<int>& area, bool) {
        if (area.size() < keep)
            for (int i : area)
                mask[i] = 0;
    });
    // «дырки» внутри бутона — яркие блики на белых лепестках, а не внешний фон
    components(mask, w, h, 0, [&](const std::vector<int>& area, bool border) {
        if (!border && area.size() < mask.size() / 25)
            for (int i : area)
                mask[i] = 255;
    });
    // край на одну точку внутрь: убирает кайму цвета фона
    const Mask copy = mask;
    for (int y = 1; y < h - 1; ++y)
        for (int x = 1; x < w - 1; ++x) {
            const size_t i = size_t(y) * w + x;
            if (copy[i] && (!copy[i - 1] || !copy[i + 1] || !copy[i - w] || !copy[i + w]))
                mask[i] = 0;
        }
    return mask;
}

// У самого края цветка точки смешаны с фоном (тёмная или серая кайма). Красим эту полосу цветом
// соседних точек из глубины цветка: форма остаётся прежней, кайма пропадает.
void cleanEdge(QImage& img, const Mask& mask, int depth)
{
    const int w = img.width(), h = img.height();
    // глубина точки: сколько шагов до фона (не больше depth + 1)
    std::vector<uchar> dist(mask.size(), 0);
    std::vector<int> wave, next;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int i = y * w + x;
            if (!mask[i])
                continue;
            const bool edge = x == 0 || y == 0 || x == w - 1 || y == h - 1
                              || !mask[i - 1] || !mask[i + 1] || !mask[i - w] || !mask[i + w];
            if (edge) {
                dist[i] = 1;
                wave.push_back(i);
            }
        }
    std::vector<int> band = wave;
    for (int d = 2; d <= depth && !wave.empty(); ++d) {
        next.clear();
        for (int i : wave) {
            const int x = i % w, y = i / w;
            const int around[4] = { x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, y > 0 ? i - w : -1, y < h - 1 ? i + w : -1 };
            for (int n : around)
                if (n >= 0 && mask[n] && !dist[n]) {
                    dist[n] = uchar(d);
                    next.push_back(n);
                }
        }
        band.insert(band.end(), next.begin(), next.end());
        wave.swap(next);
    }
    // от глубины к краю: каждая точка полосы берёт средний цвет более глубоких соседей
    QRgb* px = reinterpret_cast<QRgb*>(img.bits());
    std::sort(band.begin(), band.end(), [&](int a, int b) { return dist[a] > dist[b]; });
    for (int i : band) {
        const int x = i % w, y = i / w;
        int r = 0, g = 0, b = 0, n = 0;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int xx = x + dx, yy = y + dy;
                if (xx < 0 || yy < 0 || xx >= w || yy >= h)
                    continue;
                const int j = yy * w + xx;
                // глубже — это дальше от фона: либо за пределами полосы, либо с большей глубиной
                if (mask[j] && (dist[j] == 0 || dist[j] > dist[i])) {
                    r += qRed(px[j]); g += qGreen(px[j]); b += qBlue(px[j]);
                    ++n;
                }
            }
        if (n)
            px[i] = qRgba(r / n, g / n, b / n, qAlpha(px[i]));
    }
}

// мягкий край: среднее по квадрату (2r+1)²
Mask blurred(const Mask& mask, int w, int h, int r)
{
    Mask tmp(mask.size()), out(mask.size());
    const int n = 2 * r + 1;
    for (int y = 0; y < h; ++y) {
        int sum = 0;
        for (int x = -r; x <= r; ++x)
            sum += mask[size_t(y) * w + std::clamp(x, 0, w - 1)];
        for (int x = 0; x < w; ++x) {
            tmp[size_t(y) * w + x] = uchar(sum / n);
            sum += mask[size_t(y) * w + std::min(w - 1, x + r + 1)] - mask[size_t(y) * w + std::max(0, x - r)];
        }
    }
    for (int x = 0; x < w; ++x) {
        int sum = 0;
        for (int y = -r; y <= r; ++y)
            sum += tmp[size_t(std::clamp(y, 0, h - 1)) * w + x];
        for (int y = 0; y < h; ++y) {
            out[size_t(y) * w + x] = uchar(sum / n);
            sum += tmp[size_t(std::min(h - 1, y + r + 1)) * w + x] - tmp[size_t(std::max(0, y - r)) * w + x];
        }
    }
    return out;
}

QRect opaqueBounds(const QImage& img, int top, int bottom)
{
    int minX = img.width(), minY = img.height(), maxX = -1, maxY = -1;
    for (int y = std::max(0, top); y <= std::min(img.height() - 1, bottom); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            if (qAlpha(line[x]) > 200) {
                minX = std::min(minX, x); maxX = std::max(maxX, x);
                minY = std::min(minY, y); maxY = std::max(maxY, y);
            }
        }
    }
    return maxX < 0 ? QRect() : QRect(QPoint(minX, minY), QPoint(maxX, maxY));
}

QRect opaqueBounds(const QImage& img)
{
    return opaqueBounds(img, 0, img.height() - 1);
}

// квадрат вокруг бутона (верхняя треть цветка) из исходного фото
QImage headThumb(const QImage& original, const QImage& cut, const QRect& flower)
{
    QRect head = opaqueBounds(cut, flower.top(), flower.top() + flower.height() / 3);
    if (head.isNull())
        head = flower;
    int side = int(std::max(head.width(), flower.height() / 3) * 1.3);
    side = std::min({ side, original.width(), original.height() });
    int x = head.center().x() - side / 2;
    int y = flower.top() - side / 10;
    x = std::clamp(x, 0, original.width() - side);
    y = std::clamp(y, 0, original.height() - side);

    QImage thumb(kThumbSize, kThumbSize, QImage::Format_RGB32);
    thumb.fill(Qt::white);   // под прозрачным PNG — белый фон
    QPainter p(&thumb);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(thumb.rect(), original, QRect(x, y, side, side));
    p.end();
    return thumb;
}

}  // namespace

FlowerPictures makeFlowerPictures(const QImage& photo, bool removeBackground, int tolerance, QString* error)
{
    if (photo.isNull()) {
        *error = QStringLiteral("Не удалось открыть фото — нужен файл JPG или PNG");
        return {};
    }
    if (photo.width() < 150 || photo.height() < 150) {
        *error = QStringLiteral("Фото слишком маленькое — нужно хотя бы 150×150 точек");
        return {};
    }
    // большие фото уменьшаем: для картинки в букете хватает 1200 точек
    const QImage original = photo.scaled(std::min(photo.width(), 1200), std::min(photo.height(), 1200), Qt::KeepAspectRatio, Qt::SmoothTransformation)
                                .convertToFormat(QImage::Format_ARGB32);
    QImage img = original;
    const int w = img.width(), h = img.height();
    // PNG с уже прозрачным фоном вырезать не нужно
    const bool transparent = qAlpha(img.pixel(0, 0)) < 20 && qAlpha(img.pixel(w - 1, 0)) < 20;
    if (removeBackground && !transparent) {
        const Mask mask = flowerMask(img, std::clamp(tolerance, 6, 45));
        cleanEdge(img, mask, 5);
        const Mask alpha = blurred(mask, w, h, 2);
        for (int y = 0; y < h; ++y) {
            QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
            for (int x = 0; x < w; ++x)
                line[x] = qRgba(qRed(line[x]), qGreen(line[x]), qBlue(line[x]), alpha[size_t(y) * w + x]);
        }
    }
    const QRect r = opaqueBounds(img);
    if (r.isNull() || r.width() < 20 || r.height() < 20) {
        *error = QStringLiteral("На фото не нашёлся цветок — снимите его на ровном однотонном фоне");
        return {};
    }
    if (removeBackground && !transparent && qint64(r.width()) * r.height() > qint64(w) * h * 97 / 100) {
        *error = QStringLiteral("Фон не получилось отделить — нужен ровный однотонный фон без предметов");
        return {};
    }

    // цветок до 140×235 единиц, по центру, верхушка на 20 единицах (3 точки на единицу)
    const double k = std::min(420.0 / r.width(), 705.0 / r.height());
    const QSizeF size(r.width() * k, r.height() * k);
    FlowerPictures out;
    out.sprite = QImage(kSpriteWidth, kSpriteHeight, QImage::Format_ARGB32_Premultiplied);
    out.sprite.fill(Qt::transparent);
    QPainter p(&out.sprite);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRectF(QPointF((kSpriteWidth - size.width()) / 2, 60), size), img, r);
    p.end();
    out.thumb = headThumb(original, img, r);
    error->clear();
    return out;
}

QImage makeFlowerSprite(const QImage& photo, bool removeBackground, QString* error)
{
    return makeFlowerPictures(photo, removeBackground, kDefaultTolerance, error).sprite;
}

QImage makeProductPhoto(const QImage& photo, QString* error)
{
    if (photo.isNull()) {
        *error = QStringLiteral("Не удалось открыть фото — нужен файл JPG или PNG");
        return {};
    }
    if (photo.width() < 400 || photo.height() < 400) {
        *error = QStringLiteral("Фото слишком маленькое — нужно хотя бы 400×400 точек");
        return {};
    }
    error->clear();
    QImage img = photo.width() > kPhotoSide || photo.height() > kPhotoSide
                     ? photo.scaled(kPhotoSide, kPhotoSide, Qt::KeepAspectRatio, Qt::SmoothTransformation) : photo;
    // прозрачный PNG кладём на белое: JPEG прозрачности не хранит
    QImage flat(img.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    QPainter p(&flat);
    p.drawImage(0, 0, img);
    p.end();
    return flat;
}

QString headColor(const QImage& sprite, bool green)
{
    const QImage img = sprite.convertToFormat(QImage::Format_ARGB32);
    const QRect r = opaqueBounds(img);
    if (r.isNull())
        return {};
    // бутон — верхняя треть цветка; у зелени берём её всю
    const int bottom = green ? r.bottom() : r.top() + r.height() / 3;
    double sum[2][3] = {};
    int count[2] = {};
    for (int y = r.top(); y <= bottom; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = r.left(); x <= r.right(); ++x) {
            const QRgb c = line[x];
            if (qAlpha(c) < 200)
                continue;
            // листья и стебель не красят точку цветка
            const bool leaf = qGreen(c) > qRed(c) + 12 && qGreen(c) > qBlue(c) + 12;
            const int k = leaf && !green ? 1 : 0;
            sum[k][0] += qRed(c);
            sum[k][1] += qGreen(c);
            sum[k][2] += qBlue(c);
            ++count[k];
        }
    }
    const int k = count[0] ? 0 : 1;
    if (!count[k])
        return {};
    return QColor(qRound(sum[k][0] / count[k]), qRound(sum[k][1] / count[k]), qRound(sum[k][2] / count[k])).name();
}

}  // namespace fb
