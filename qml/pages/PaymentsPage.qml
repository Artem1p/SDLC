import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Способ оплаты по умолчанию. Оплата — при получении курьеру; данные карт приложение не хранит.
SubPage {
    id: root
    title: "Способ оплаты"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.gap
        anchors.rightMargin: Theme.gap
        spacing: 12

        Repeater {
            model: [ { t: "Картой при получении", n: "курьер принимает банковские карты", e: "💳" },
                     { t: "Наличными при получении", n: "сдачу привезём", e: "💵" } ]
            delegate: Card {
                required property var modelData
                required property int index
                readonly property bool main: UserData.payment === index
                Layout.fillWidth: true
                implicitHeight: 68
                radius: 18
                selected: main
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12
                    Text { text: modelData.e; font.pixelSize: 22 }
                    Column {
                        Layout.fillWidth: true
                        Text { text: modelData.t; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        Text { text: modelData.n; color: Theme.muted; font.pixelSize: 12 }
                    }
                    Text { visible: parent.parent.main; text: "✓"; color: Theme.brand; font.pixelSize: 20; font.bold: true }
                }
                TapHandler { onTapped: UserData.payment = index }
            }
        }

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "🔒 Оплата онлайн появится позже. Приложение не запрашивает и не хранит данные банковских карт."
            color: Theme.muted; font.pixelSize: 12
        }
        Item { Layout.fillHeight: true }
    }
}
