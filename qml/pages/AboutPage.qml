import QtQuick
import QtQuick.Layouts
import FlowerBox

// О приложении
SubPage {
    id: root
    required property Shop shop
    readonly property var info: shop.info

    title: "О приложении"

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 10

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 10
                Layout.preferredWidth: 96; Layout.preferredHeight: 96
                source: "qrc:/qt/qml/FlowerBox/resources/images/logo.png"
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
            Text { Layout.alignment: Qt.AlignHCenter; text: "FlowerBox"; color: Theme.brand; font.pixelSize: 26; font.italic: true; font.bold: true }
            Text { Layout.alignment: Qt.AlignHCenter; text: "Версия 1.2"; color: Theme.muted; font.pixelSize: 13 }
            Card {
                Layout.fillWidth: true
                Layout.topMargin: 8
                implicitHeight: about.implicitHeight + 26
                radius: 16
                Text {
                    id: about
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 13 }
                    wrapMode: Text.WordWrap; color: Theme.ink; font.pixelSize: 13; lineHeight: 1.15
                    text: "Магазин цветов: готовые букеты и букеты, собранные своими руками. Букеты, цветы и цены выставляет флорист магазина, фото цветов — его собственные. Приложение написано на C++ и Qt."
                }
            }
            // Магазин: то, что флорист указал в панели, — телефон, адрес, часы доставки
            Card {
                visible: root.info.hours !== undefined
                Layout.fillWidth: true
                implicitHeight: contacts.implicitHeight + 26
                radius: 16
                ColumnLayout {
                    id: contacts
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 13 }
                    spacing: 6
                    Text { text: root.info.name || "Магазин"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                    Text { text: "Доставка " + (root.info.hours || ""); color: Theme.muted; font.pixelSize: 13 }
                    Text { visible: text.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: root.info.address || ""; color: Theme.muted; font.pixelSize: 13 }
                    Chip {
                        visible: (root.info.phone || "").length > 0
                        text: "📞 " + (root.info.phone || "")
                        implicitHeight: 34
                        onClicked: Qt.openUrlExternally("tel:" + root.info.phone)
                    }
                }
            }
            Card {
                Layout.fillWidth: true
                implicitHeight: 52
                radius: 16
                Text { anchors { left: parent.left; leftMargin: 13; verticalCenter: parent.verticalCenter }
                       text: "Политика и условия"; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                Text { anchors { right: parent.right; rightMargin: 13; verticalCenter: parent.verticalCenter }
                       text: "›"; color: Theme.brand; font.pixelSize: 24 }
                TapHandler { onTapped: Nav.open("policy", {}) }
            }
        }
    }
}
