import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Настройки уведомлений: заказы, важные даты, акции, куда присылать (REQ-FUNC-011)
SubPage {
    id: root
    title: "Уведомления"

    // строка «иконка — название — переключатель»; key — поле в UserData.notify
    component SettingRow: RowLayout {
        id: row
        property string icon
        property string label
        property string note
        property string key
        Layout.fillWidth: true
        spacing: 12
        Rectangle { width: 36; height: 36; radius: 12; color: Theme.soft; Text { anchors.centerIn: parent; text: row.icon; font.pixelSize: 16 } }
        Column {
            Layout.fillWidth: true
            Text { width: parent.width; text: row.label; color: Theme.ink; font.pixelSize: 14; font.bold: true; wrapMode: Text.WordWrap }
            Text { visible: row.note.length > 0; text: row.note; color: Theme.muted; font.pixelSize: 11 }
        }
        Toggle { checked: UserData.notify[row.key]; onToggled: UserData.setNotify(row.key, checked) }
    }

    component Group: Card {
        default property alias rows: list.data
        Layout.fillWidth: true
        implicitHeight: list.implicitHeight + 28
        ColumnLayout {
            id: list
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
            spacing: 14
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 10

            Text { text: "ЗАКАЗЫ"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Group {
                SettingRow { icon: "🛵"; label: "Статус доставки"; note: "собран, в пути, вручён"; key: "delivery" }
                SettingRow { icon: "📷"; label: "Фото от флориста"; note: "до отправки курьеру"; key: "photo" }
                SettingRow { icon: "⭐"; label: "Попросить оценить заказ"; key: "rate" }
            }

            Text { Layout.topMargin: 6; text: "ВАЖНЫЕ ДАТЫ"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Group {
                SettingRow { icon: "🎂"; label: "Напоминать о датах"; note: "из раздела «Важные даты»"; key: "dates" }
                Text { text: "Напомнить заранее"; color: Theme.ink; font.pixelSize: 13; font.bold: true }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: ["за 1 день", "за 3 дня", "за неделю"]
                        delegate: Chip {
                            required property string modelData
                            required property int index
                            text: modelData
                            selected: UserData.notify.before === index
                            onClicked: UserData.setNotify("before", index)
                        }
                    }
                }
                Text { text: "Во сколько"; color: Theme.ink; font.pixelSize: 13; font.bold: true }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: ["08:00", "09:00", "12:00", "19:00"]
                        delegate: Chip {
                            required property string modelData
                            required property int index
                            text: modelData
                            selected: UserData.notify.at === index
                            onClicked: UserData.setNotify("at", index)
                        }
                    }
                }
            }

            Text { Layout.topMargin: 6; text: "АКЦИИ И БОНУСЫ"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Group {
                SettingRow { icon: "🌸"; label: "Скидки и новинки"; key: "promo" }
                SettingRow { icon: "🎁"; label: "Начисление бонусов"; key: "bonus" }
                SettingRow { icon: "📉"; label: "Подешевел букет из избранного"; key: "price" }
            }

            Text { Layout.topMargin: 6; text: "КУДА ПРИСЫЛАТЬ"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: ["🔔 Push", "💬 SMS", "✉ E-mail"]
                    delegate: Chip {
                        required property string modelData
                        required property int index
                        text: modelData
                        selected: UserData.notify.channel === index
                        onClicked: UserData.setNotify("channel", index)
                    }
                }
            }
        }
    }
}
