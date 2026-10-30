#pragma once

#include <QList>
#include <QString>

// Правила упаковки букета (REQ-FUNC-007). Без зависимостей от интерфейса — проверяются тестами.
namespace fb {

inline constexpr int kSheetPrice = 2;      // BYN за лист бумаги
inline constexpr int kStemsPerSheet = 5;   // столько стеблей оборачивает один лист
inline constexpr int kMinSheets = 2;

struct PackSize {
    QString id;
    int maxStems;
    int diameterCm;
    int price;
};

// Минимум листов бумаги: один лист на пять стеблей, но не меньше двух
int minSheets(int stems);

const QList<PackSize>& boxSizes();
const QList<PackSize>& basketSizes();

// Индекс самого маленького размера, в который помещается букет; -1 — не помещается ни в один
int smallestFitting(const QList<PackSize>& sizes, int stems);

}  // namespace fb
