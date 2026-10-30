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

}  // namespace fb
