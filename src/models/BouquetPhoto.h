#pragma once

#include <QImage>
#include <QList>
#include <QString>

#include "core/BouquetLayout.h"

namespace fb {

// Собирает реалистичное студийное фото букета (720×720) по выбранным покупателем цветам, зелени,
// схеме расположения (mix, center, sides, rows), типу упаковки (paper, box, basket), числу листов и виду/цвету.
QImage renderBouquetPhoto(const QList<StemGroup>& heads,
                          const QList<StemGroup>& greens,
                          const QString& arrangement,
                          const QString& pack,
                          int colorIndex,
                          int extraSheets);

}  // namespace fb
