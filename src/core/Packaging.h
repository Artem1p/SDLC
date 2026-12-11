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

// Цвета упаковки; adjective согласуется с «бумага», «коробка», «корзина»
struct PackColor {
    QString name;
    QString adjective;
    QString hex;
};
const QList<PackColor>& packColors();
inline constexpr int kKraftColor = 3;   // натуральный цвет корзины

// Конкретный вариант оформления упаковки: отличается не только цветом, но и видом/фактурой/формой
struct PackVariant {
    QString title;   // название карточки: «Пудровая матовая», «Розовая глянцевая», «Бархатный цилиндр»
    QString kind;    // вид/фактура: «Матовая плёнка», «Глянцевый перламутр», «Полупрозрачная калька»…
    QString group;   // фильтр вида: «Матовая», «Глянцевая», «Шляпная», «Бархат»…
    QString photo;   // имя фото в resources/pack/photos/
};
QString packTypePhoto(const QString& pack);
const QList<PackVariant>& packVariants(const QString& pack);

// Форма слова для числа: 1 роза, 2 розы, 5 роз
QString plural(int n, const QString& one, const QString& few, const QString& many);

}  // namespace fb
