#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Сведения о магазине, которые задаёт флорист в панели: как называется, куда звонить, когда работает
// и как быстро доставляет. Из часов работы получаются интервалы доставки для оформления заказа.
namespace fb {

struct ShopInfo {
    QString name = QStringLiteral("FlowerBox");
    QString phone;                 // +375291234567 или пусто — тогда кнопки «Позвонить» в приложении нет
    QString address;               // адрес магазина для покупателя, можно пусто
    int openHour = 9;              // первая доставка начинается в это время
    int closeHour = 21;            // последняя заканчивается в это время
    int deliveryMinutes = 25;      // сколько курьер в пути
    int prepareMinutes = 90;       // сколько нужно, чтобы собрать букет и передать курьеру

    QJsonObject toJson() const;
};

ShopInfo shopInfoFromJson(const QJsonObject& o);

inline constexpr int kSlotHours = 2;        // доставка в двухчасовой интервал
inline constexpr int kMinDeliveryMinutes = 5;
inline constexpr int kMaxDeliveryMinutes = 180;

// Проверка настроек из формы панели: текст ошибки или пустая строка
QString checkShopInfo(const ShopInfo& info);

// Интервалы, в которые ещё можно доставить: сегодня — те, к началу которых букет успеют собрать,
// завтра — все. Вид: «Сегодня 18–20», «Завтра 10–12».
QStringList deliverySlots(const ShopInfo& info, const QDateTime& now);

// «9:00–21:00»
QString workingHours(const ShopInfo& info);

}  // namespace fb
