#include "core/Validation.h"

#include <QRegularExpression>
#include <QUrl>

#include "core/Catalog.h"

namespace fb::check {

namespace {

QString digitsOf(const QString& s)
{
    QString d;
    for (const QChar c : s)
        if (c.isDigit())
            d += c;
    return d;
}

}  // namespace

QString name(const QString& s)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Введите имя");
    if (t.size() < 2)
        return QStringLiteral("Имя слишком короткое");
    if (t.size() > 40)
        return QStringLiteral("Имя слишком длинное — до 40 символов");
    static const QRegularExpression re(QStringLiteral("^[\\p{L}]+([ '\\-][\\p{L}]+)*$"));
    if (!re.match(t).hasMatch())
        return QStringLiteral("Имя — только буквы, пробел и дефис");
    return {};
}

QString normalizedPhone(const QString& s)
{
    QString d = digitsOf(s);
    // принимаем «+375 29 …», «375 29 …», «80 29 …» и просто «29 …»
    if (d.startsWith(QLatin1String("375")))
        d = d.mid(3);
    else if (d.startsWith(QLatin1String("80")) && d.size() == 11)
        d = d.mid(2);
    if (d.size() != 9)
        return {};
    static const QStringList codes { "25", "29", "33", "44" };
    if (!codes.contains(d.left(2)))
        return {};
    return QStringLiteral("+375") + d;
}

QString phone(const QString& s)
{
    const QString d = digitsOf(s);
    if (d.isEmpty())
        return QStringLiteral("Введите номер телефона");
    if (!normalizedPhone(s).isEmpty())
        return {};
    const QString local = d.startsWith(QLatin1String("375")) ? d.mid(3) : d;
    if (local.size() < 9)
        return QStringLiteral("В номере не хватает цифр");
    if (local.size() > 9)
        return QStringLiteral("В номере лишние цифры");
    return QStringLiteral("Неверный код оператора — нужен 25, 29, 33 или 44");
}

QString password(const QString& s)
{
    if (s.isEmpty())
        return QStringLiteral("Введите пароль");
    if (s.size() < 6)
        return QStringLiteral("Пароль — не короче 6 символов");
    if (s.size() > 64)
        return QStringLiteral("Пароль — не длиннее 64 символов");
    if (s.contains(QLatin1Char(' ')))
        return QStringLiteral("В пароле не должно быть пробелов");
    bool letter = false, digit = false;
    for (const QChar c : s) {
        letter |= c.isLetter();
        digit |= c.isDigit();
    }
    if (!letter || !digit)
        return QStringLiteral("Пароль должен содержать буквы и цифры");
    return {};
}

QString passwordRepeat(const QString& pass, const QString& repeat)
{
    if (repeat.isEmpty())
        return QStringLiteral("Повторите пароль");
    return pass == repeat ? QString() : QStringLiteral("Пароли не совпадают");
}

QString email(const QString& s)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return {};
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9.\\-]+\\.[A-Za-z]{2,}$"));
    return re.match(t).hasMatch() && !t.contains(QLatin1String("..")) ? QString() : QStringLiteral("Неверный e-mail — пример: name@mail.by");
}

QString birthday(const QString& s, const QDate& today)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return {};
    static const QRegularExpression re(QStringLiteral("^(\\d{2})\\.(\\d{2})\\.(\\d{4})$"));
    const QRegularExpressionMatch m = re.match(t);
    if (!m.hasMatch())
        return QStringLiteral("Дата в формате ДД.ММ.ГГГГ");
    const QDate d(m.captured(3).toInt(), m.captured(2).toInt(), m.captured(1).toInt());
    if (!d.isValid())
        return QStringLiteral("Такой даты нет");
    if (d > today)
        return QStringLiteral("Дата рождения не может быть в будущем");
    if (d < today.addYears(-120))
        return QStringLiteral("Проверьте год рождения");
    return {};
}

QString address(const QString& s)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Введите адрес");
    if (t.size() < 5)
        return QStringLiteral("Адрес слишком короткий");
    if (t.size() > 150)
        return QStringLiteral("Адрес слишком длинный");
    if (digitsOf(t).isEmpty())
        return QStringLiteral("Укажите номер дома");
    return {};
}

QString title(const QString& s, int max)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Заполните поле");
    if (t.size() > max)
        return QStringLiteral("Не длиннее %1 символов").arg(max);
    return {};
}

QString optional(const QString& s, int max)
{
    return s.trimmed().size() > max ? QStringLiteral("Не длиннее %1 символов").arg(max) : QString();
}

QString dayOfMonth(const QString& day, int month)
{
    const QString t = day.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Введите день");
    bool ok = false;
    const int d = t.toInt(&ok);
    if (!ok)
        return QStringLiteral("День — это число");
    // 29 февраля бывает (високосный год), 30 февраля — нет
    if (d < 1 || month < 1 || month > 12 || d > QDate(2024, month, 1).daysInMonth())
        return QStringLiteral("В этом месяце нет такого дня");
    return {};
}

QString review(const QString& s)
{
    const QString t = s.trimmed();
    if (t.size() < 3)
        return QStringLiteral("Напишите хотя бы пару слов");
    if (t.size() > 1000)
        return QStringLiteral("Отзыв — до 1000 символов");
    return {};
}

QString promo(const QString& s)
{
    const QString t = s.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Введите промокод");
    return promoPercent(t) > 0 ? QString() : QStringLiteral("Такого промокода нет");
}

QString serverUrl(const QString& s)
{
    QString t = s.trimmed();
    if (t.isEmpty())
        return QStringLiteral("Введите адрес сервера");
    if (!t.contains(QLatin1String("://")))
        t.prepend(QStringLiteral("http://"));
    const QUrl u(t, QUrl::StrictMode);
    if (!u.isValid() || u.host().isEmpty() || (u.scheme() != QLatin1String("http") && u.scheme() != QLatin1String("https")))
        return QStringLiteral("Неверный адрес — пример: http://192.168.1.10:8080");
    if (u.port() == 0 || u.port() > 65535)
        return QStringLiteral("Неверный порт");
    return {};
}

QString price(const QString& s, int min, int max)
{
    bool ok = false;
    const int v = s.trimmed().toInt(&ok);
    if (s.trimmed().isEmpty())
        return QStringLiteral("Введите цену");
    if (!ok)
        return QStringLiteral("Цена — целое число");
    if (v < min || v > max)
        return QStringLiteral("Цена от %1 до %2 BYN").arg(min).arg(max);
    return {};
}

QString code(const QString& s)
{
    static const QRegularExpression re(QStringLiteral("^\\d{4}$"));
    return re.match(s.trimmed()).hasMatch() ? QString() : QStringLiteral("Код — 4 цифры");
}

}  // namespace fb::check
