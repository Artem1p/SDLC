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

QString packTypePhoto(const QString& pack)
{
    if (pack == QLatin1String("box"))
        return QStringLiteral("type_box.jpg");
    if (pack == QLatin1String("basket"))
        return QStringLiteral("type_basket.jpg");
    return QStringLiteral("type_paper.jpg");
}

const QList<PackVariant>& packVariants(const QString& pack)
{
    static const QList<PackVariant> paper = {
        { QStringLiteral("Пудровая матовая"),   QStringLiteral("Матовая плёнка"),         QStringLiteral("Матовая"),        QStringLiteral("paper_0.jpg") },
        { QStringLiteral("Розовая глянцевая"),  QStringLiteral("Глянцевый перламутр"),    QStringLiteral("Глянцевая"),      QStringLiteral("paper_1.jpg") },
        { QStringLiteral("Белая калька"),       QStringLiteral("Полупрозрачная калька"),  QStringLiteral("Калька и тишью"), QStringLiteral("paper_2.jpg") },
        { QStringLiteral("Натуральный крафт"),  QStringLiteral("Фактурная крафт-бумага"), QStringLiteral("Крафт"),          QStringLiteral("paper_3.jpg") },
        { QStringLiteral("Лавандовая матовая"), QStringLiteral("Двухсторонняя матовая"),  QStringLiteral("Матовая"),        QStringLiteral("paper_4.jpg") },
        { QStringLiteral("Мятная тишью"),       QStringLiteral("Жатая бумага тишью"),     QStringLiteral("Калька и тишью"), QStringLiteral("paper_5.jpg") },
        { QStringLiteral("Голубая глянцевая"),  QStringLiteral("Глянцевый металлик"),     QStringLiteral("Глянцевая"),      QStringLiteral("paper_6.jpg") },
        { QStringLiteral("Графитовый сатин"),   QStringLiteral("Матовый сатин с кантом"), QStringLiteral("Матовая"),        QStringLiteral("paper_7.jpg") },
    };
    static const QList<PackVariant> box = {
        { QStringLiteral("Пудровая шляпная"),    QStringLiteral("Круглая с атласным бантом"), QStringLiteral("Шляпная"),             QStringLiteral("box_0.jpg") },
        { QStringLiteral("Розовый бархат"),      QStringLiteral("Высокий бархатный цилиндр"), QStringLiteral("Бархат и велюр"),      QStringLiteral("box_1.jpg") },
        { QStringLiteral("Белая квадратная"),    QStringLiteral("Квадратная матовая"),        QStringLiteral("Квадратная и сумочка"), QStringLiteral("box_2.jpg") },
        { QStringLiteral("Крафтовая эко"),       QStringLiteral("Широкая шляпная с лентой"),  QStringLiteral("Шляпная"),             QStringLiteral("box_3.jpg") },
        { QStringLiteral("Лавандовая сумочка"),  QStringLiteral("Трапеция с ручками-шнуром"), QStringLiteral("Квадратная и сумочка"), QStringLiteral("box_4.jpg") },
        { QStringLiteral("Мятная шляпная"),      QStringLiteral("Низкая широкая с бантом"),   QStringLiteral("Шляпная"),             QStringLiteral("box_5.jpg") },
        { QStringLiteral("Голубой велюр"),       QStringLiteral("Цилиндр из мягкого велюра"), QStringLiteral("Бархат и велюр"),      QStringLiteral("box_6.jpg") },
        { QStringLiteral("Графитовая люкс"),     QStringLiteral("Шляпная с тёмной лентой"),   QStringLiteral("Шляпная"),             QStringLiteral("box_7.jpg") },
    };
    static const QList<PackVariant> basket = {
        { QStringLiteral("Пудровое лукошко"),    QStringLiteral("Круглое плетение из ивы"),   QStringLiteral("Ивовая лоза"),    QStringLiteral("basket_0.jpg") },
        { QStringLiteral("Розовый ротанг"),      QStringLiteral("Круглая с витыми ручками"),  QStringLiteral("Ротанг и трава"), QStringLiteral("basket_1.jpg") },
        { QStringLiteral("Белёная лоза"),        QStringLiteral("Овальная белая ива"),        QStringLiteral("Ивовая лоза"),    QStringLiteral("basket_2.jpg") },
        { QStringLiteral("Натуральная ива"),     QStringLiteral("Золотистая ручная лоза"),    QStringLiteral("Ивовая лоза"),    QStringLiteral("basket_3.jpg") },
        { QStringLiteral("Лавандовое кашпо"),    QStringLiteral("Плетёное кашпо без дуги"),   QStringLiteral("Кашпо и дерево"), QStringLiteral("basket_4.jpg") },
        { QStringLiteral("Мятный ящик-кашпо"),   QStringLiteral("Деревянное реечное кашпо"),  QStringLiteral("Кашпо и дерево"), QStringLiteral("basket_5.jpg") },
        { QStringLiteral("Голубая плетёная"),    QStringLiteral("Морская трава с ручками"),   QStringLiteral("Ротанг и трава"), QStringLiteral("basket_6.jpg") },
        { QStringLiteral("Графитовая лоза"),     QStringLiteral("Тёмное ивовое плетение"),    QStringLiteral("Ивовая лоза"),    QStringLiteral("basket_7.jpg") },
    };
    if (pack == QLatin1String("box"))
        return box;
    if (pack == QLatin1String("basket"))
        return basket;
    return paper;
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
