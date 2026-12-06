#include "core/Packaging.h"

#include <algorithm>

namespace fb {

int minSheets(int stems)
{
    if (stems <= 0)
        return 0;
    const int bySize = (stems + kStemsPerSheet - 1) / kStemsPerSheet;
    return std::max(kMinSheets, bySize);
}

const QList<PackSize>& boxSizes()
{
    static const QList<PackSize> sizes = {
        { QStringLiteral("S"), 9, 16, 20 },
        { QStringLiteral("M"), 19, 20, 30 },
        { QStringLiteral("L"), 35, 25, 45 },
        { QStringLiteral("XL"), 51, 30, 60 },
    };
    return sizes;
}

const QList<PackSize>& basketSizes()
{
    static const QList<PackSize> sizes = {
        { QStringLiteral("S"), 11, 25, 25 },
        { QStringLiteral("M"), 25, 30, 35 },
        { QStringLiteral("L"), 51, 38, 45 },
    };
    return sizes;
}

int smallestFitting(const QList<PackSize>& sizes, int stems)
{
    for (int i = 0; i < sizes.size(); ++i) {
        if (sizes[i].maxStems >= stems)
            return i;
    }
    return -1;
}

const QList<PackColor>& packColors()
{
    static const QList<PackColor> colors = {
        { QStringLiteral("Пудровый"), QStringLiteral("пудровая"), "#f6c1d1" },
        { QStringLiteral("Розовый"), QStringLiteral("розовая"), "#ee8fb3" },
        { QStringLiteral("Белый"), QStringLiteral("белая"), "#f7f2ef" },
        { QStringLiteral("Крафт"), QStringLiteral("крафтовая"), "#d7b291" },
        { QStringLiteral("Лавандовый"), QStringLiteral("лавандовая"), "#c9b5e6" },
        { QStringLiteral("Мятный"), QStringLiteral("мятная"), "#b5dfcb" },
        { QStringLiteral("Голубой"), QStringLiteral("голубая"), "#b9d4f0" },
        { QStringLiteral("Графит"), QStringLiteral("графитовая"), "#4a3f44" },
    };
    return colors;
}

QString plural(int n, const QString& one, const QString& few, const QString& many)
{
    const int n10 = n % 10;
    const int n100 = n % 100;
    if (n10 == 1 && n100 != 11)
        return one;
    if (n10 >= 2 && n10 <= 4 && (n100 < 10 || n100 >= 20))
        return few;
    return many;
}

}  // namespace fb
