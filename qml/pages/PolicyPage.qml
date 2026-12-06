import QtQuick
import QtQuick.Layouts
import FlowerBox

// Политика конфиденциальности и условия заказа — их требуют магазины приложений
SubPage {
    title: "Политика и условия"

    readonly property var sections: [
        { h: "Какие данные мы собираем",
          t: "Имя, номер телефона, адреса доставки, e-mail и дату рождения — только то, что вы ввели сами. Для заказа — имя и телефон получателя, адрес и текст открытки." },
        { h: "Зачем они нужны",
          t: "Чтобы принять и доставить заказ, сообщить о его статусе, ответить в чате поддержки и отправить код входа. Мы не продаём и не передаём данные рекламным сетям." },
        { h: "Где хранятся",
          t: "На сервере магазина и на вашем телефоне. Пароль хранится только в виде хеша (PBKDF2, SHA-256) — его не видит даже флорист. Код входа приходит через Telegram-бота магазина." },
        { h: "Ваши права",
          t: "Данные можно изменить в «Профиль → Мои данные». Аккаунт и все данные удаляются кнопкой «Профиль → Удалить аккаунт» — сразу и без звонков в поддержку." },
        { h: "Заказ и оплата",
          t: "Цена букета фиксируется в момент заказа. Оплата — картой курьеру или наличными при получении. Если букет не понравился, напишите в поддержку в течение 24 часов после доставки." },
        { h: "Фото букетов",
          t: "Цветы живые, поэтому оттенки и форма бутонов могут немного отличаться от картинки. Состав и количество стеблей — как в описании." },
        { h: "Контакты",
          t: "Вопросы по данным и заказам — в чате «Поддержка» в приложении." }
    ]

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 10

            Text { text: "Редакция от 1 ноября 2026 г."; color: Theme.muted; font.pixelSize: 12 }

            Repeater {
                model: sections
                delegate: Card {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: body.implicitHeight + 26
                    radius: 16
                    ColumnLayout {
                        id: body
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 13 }
                        spacing: 4
                        Text { text: modelData.h; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; text: modelData.t; color: Theme.ink; font.pixelSize: 13; lineHeight: 1.15 }
                    }
                }
            }
        }
    }
}
