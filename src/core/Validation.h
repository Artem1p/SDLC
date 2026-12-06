#pragma once

#include <QDate>
#include <QString>

// Проверка ввода. Каждая функция возвращает текст ошибки для пользователя или пустую строку, если всё верно.
// Одни и те же правила работают в приложении и в панели сервера и проверяются тестами.
namespace fb::check {

// Имя: 2–40 букв, допускаются пробел, дефис и апостроф
QString name(const QString& s);
// Белорусский мобильный номер: +375 и код 25, 29, 33 или 44, всего 9 цифр после +375
QString phone(const QString& s);
// Номер вида «+375291234567»; для неверного — пустая строка
QString normalizedPhone(const QString& s);
QString password(const QString& s);
QString passwordRepeat(const QString& password, const QString& repeat);
// Необязательный e-mail: пустой — можно
QString email(const QString& s);
// Необязательная дата рождения ДД.ММ.ГГГГ: настоящая дата, не в будущем, возраст до 120 лет
QString birthday(const QString& s, const QDate& today = QDate::currentDate());
// Адрес доставки: 5–150 символов и номер дома (хотя бы одна цифра)
QString address(const QString& s);
// Короткий текст (название, повод): обязательный, не длиннее max
QString title(const QString& s, int max = 30);
// Необязательный текст не длиннее max (открытка, подсказка курьеру)
QString optional(const QString& s, int max);
// День важной даты для месяца (1–12): 31 февраля не бывает
QString dayOfMonth(const QString& day, int month);
QString review(const QString& s);
QString promo(const QString& s);
// Адрес сервера: http(s)://хост[:порт]
QString serverUrl(const QString& s);
// Цена в BYN: целое от min до max
QString price(const QString& s, int min = 1, int max = 9999);
// Код из SMS/Telegram: ровно 4 цифры
QString code(const QString& s);

}  // namespace fb::check
