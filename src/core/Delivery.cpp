#include "core/Delivery.h"

#include "core/Validation.h"

#include <algorithm>

namespace fb {

QJsonObject ShopInfo::toJson() const
{
    return { { "name", name }, { "phone", phone }, { "address", address }, { "openHour", openHour }, { "closeHour", closeHour },
             { "deliveryMinutes", deliveryMinutes }, { "prepareMinutes", prepareMinutes } };
}

ShopInfo shopInfoFromJson(const QJsonObject& o)
{
    ShopInfo d;
    ShopInfo info { o["name"].toString(d.name), o["phone"].toString(), o["address"].toString(),
                    o["openHour"].toInt(d.openHour), o["closeHour"].toInt(d.closeHour),
                    o["deliveryMinutes"].toInt(d.deliveryMinutes), o["prepareMinutes"].toInt(d.prepareMinutes) };
    // испорченный файл настроек не должен оставить магазин без интервалов доставки
    return checkShopInfo(info).isEmpty() ? info : d;
}

QString checkShopInfo(const ShopInfo& info)
{
    if (const QString e = check::title(info.name, 30); !e.isEmpty())
        return QStringLiteral("Название: ") + e.toLower();
    // у магазина может быть и городской номер, поэтому проверяется только число цифр
    const int digits = int(std::count_if(info.phone.begin(), info.phone.end(), [](QChar c) { return c.isDigit(); }));
    if (!info.phone.isEmpty() && (digits < 7 || digits > 15))
        return QStringLiteral("Телефон: от 7 до 15 цифр");
    if (const QString e = check::optional(info.address, 100); !e.isEmpty())
        return QStringLiteral("Адрес: ") + e.toLower();
    if (info.openHour < 0 || info.openHour > 23 || info.closeHour < 1 || info.closeHour > 24)
        return QStringLiteral("Часы работы — от 0 до 24");
    if (info.closeHour - info.openHour < kSlotHours)
        return QStringLiteral("Магазин должен работать хотя бы %1 часа: доставка идёт двухчасовыми интервалами").arg(kSlotHours);
    if (info.deliveryMinutes < kMinDeliveryMinutes || info.deliveryMinutes > kMaxDeliveryMinutes)
        return QStringLiteral("Время в пути — от %1 до %2 минут").arg(kMinDeliveryMinutes).arg(kMaxDeliveryMinutes);
    if (info.prepareMinutes < 0 || info.prepareMinutes > 24 * 60)
        return QStringLiteral("Время на сборку — от 0 до 1440 минут");
    return {};
}

QStringList deliverySlots(const ShopInfo& info, const QDateTime& now)
{
    QStringList today, tomorrow;
    const int ready = now.time().hour() * 60 + now.time().minute() + info.prepareMinutes;
    for (int h = info.openHour; h + kSlotHours <= info.closeHour; h += kSlotHours) {
        const QString hours = QStringLiteral("%1–%2").arg(h).arg(h + kSlotHours);
        if (h * 60 >= ready)
            today << QStringLiteral("Сегодня ") + hours;
        tomorrow << QStringLiteral("Завтра ") + hours;
    }
    return today + tomorrow;
}

QString workingHours(const ShopInfo& info)
{
    return QStringLiteral("%1:00–%2:00").arg(info.openHour).arg(info.closeHour);
}

}  // namespace fb
