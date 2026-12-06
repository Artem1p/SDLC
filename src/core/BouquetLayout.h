#pragma once

#include <QList>
#include <QString>
#include <QVariantMap>

// Раскладка картинки букета в конструкторе (REQ-FUNC-005): где на холсте 200×200 стоит каждый цветок.
// Интерфейс только рисует готовый список, поэтому правила проверяются тестами.
namespace fb {

inline constexpr int kVisibleHeads = 15;   // больше головок на картинке не помещается
// точка связки: сюда сходятся стебли (внутри упаковки, у нижнего края холста)
inline constexpr double kBindX = 100;
inline constexpr double kBindY = 182;

// Сколько стеблей одного вида; sprite — имя картинки цветка
struct StemGroup {
    QString sprite;
    int count = 0;
};

// Один цветок на картинке: (x, y) — центр головки, rotation — наклон всего цветка вокруг головки.
// Картинка цветка — цветок в полный рост на холсте 160×260 единиц, головка в точке (80, 45).
struct Placed {
    QString sprite;
    double x = 0;
    double y = 0;
    double rotation = 0;
    double scale = 1;
};

// Порядок в результате — порядок рисования: зелень, листья, затем головки от верхних к нижним.
// heads — виды цветов в порядке списка, greens — зелень (euca, gyps);
// arrangement — mix, center, sides или rows (первый вид в центре, слева или сверху)
QList<Placed> bouquetLayout(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement);

// ---------- мозаика: букет сверху ----------
// В «Собери сам» букет показан сверху: каждый стебель — точка своего цвета, видно, как цветы расположены.
// Холст 200×200, центр букета (100, 100); точки цветов лежат в круге радиуса kMosaicRadius,
// зелень — кольцом вокруг них.
inline constexpr int kMosaicMax = 91;            // столько точек помещается (центр и 5 колец по 6, 12 … 30)
inline constexpr double kMosaicRadius = 70;

struct Dot {
    QString sprite;
    double x = 0;
    double y = 0;
    double r = 0;       // радиус точки
    bool green = false;
};

// Порядок — порядок рисования: сначала зелень, потом цветы. arrangement: mix — вперемешку,
// center — первый вид в середине, sides — виды слева направо, rows — сверху вниз полосами.
QList<Dot> mosaicLayout(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement);

// Всё для картинки букета в QML: раскладка, упаковка (paper, basket, box), цвет и число лишних листов
QVariantMap previewSpec(const QList<StemGroup>& heads, const QList<StemGroup>& greens, const QString& arrangement,
                        const QString& pack, int color, int extraSheets);

}  // namespace fb
