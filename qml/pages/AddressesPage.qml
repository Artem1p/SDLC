import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Мои адреса: основной адрес подставляется при оформлении заказа
SubPage {
    id: root
    title: "Мои адреса"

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

            Repeater {
                model: UserData.addresses
                delegate: Card {
                    id: addr
                    required property var modelData
                    required property int index
                    readonly property bool main: UserData.defaultAddress === index
                    Layout.fillWidth: true
                    implicitHeight: body.implicitHeight + 28
                    selected: main
                    RowLayout {
                        id: body
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 12
                        Rectangle {
                            Layout.alignment: Qt.AlignTop
                            width: 42; height: 42; radius: 14; color: Theme.soft
                            Text { anchors.centerIn: parent; text: addr.modelData.icon; font.pixelSize: 20 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: addr.modelData.title; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                            Text { Layout.fillWidth: true; text: addr.modelData.line; color: Theme.ink; font.pixelSize: 12; wrapMode: Text.WordWrap }
                            Text { Layout.fillWidth: true; visible: addr.modelData.note.length > 0; text: addr.modelData.note; color: Theme.muted; font.pixelSize: 11; wrapMode: Text.WordWrap }
                            RowLayout {
                                spacing: 12
                                Rectangle {
                                    visible: addr.main
                                    width: mainText.implicitWidth + 12; height: 18; radius: 6; color: Theme.brand
                                    Text { id: mainText; anchors.centerIn: parent; text: "ОСНОВНОЙ"; color: "white"; font.pixelSize: 9; font.bold: true }
                                }
                                Text {
                                    text: "Удалить"; color: Theme.muted; font.pixelSize: 11; font.bold: true
                                    TapHandler {
                                        onTapped: {
                                            const list = UserData.addresses.slice()
                                            list.splice(addr.index, 1)
                                            UserData.setAddresses(list)
                                            UserData.defaultAddress = Math.max(0, Math.min(UserData.defaultAddress, list.length - 1))
                                        }
                                    }
                                }
                            }
                        }
                        Rectangle {
                            width: 24; height: 24; radius: 12
                            color: "white"; border.color: addr.main ? Theme.brand : Theme.soft2; border.width: 2
                            Rectangle { anchors.centerIn: parent; visible: addr.main; width: 12; height: 12; radius: 6; color: Theme.brand }
                        }
                    }
                    TapHandler { onTapped: UserData.defaultAddress = addr.index }
                }
            }

            PrimaryButton {
                Layout.fillWidth: true
                secondary: true
                text: "+ Добавить адрес"
                onClicked: add.open()
            }

            Text { Layout.topMargin: 6; text: "ПОДСКАЗКА"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Card {
                Layout.fillWidth: true
                implicitHeight: hint.implicitHeight + 28
                Text {
                    id: hint
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    wrapMode: Text.WordWrap
                    text: "📍 Основной адрес подставится при оформлении заказа. Адрес получателя-сюрприза можно не указывать — уточним сами."
                    color: Theme.ink; font.pixelSize: 13
                }
            }
        }
    }

    Sheet {
        id: add
        property int icon: 0
        readonly property var icons: ["🏠", "💼", "👩", "❤️", "📍"]
        property bool submitted: false
        onOpened: { titleField.text = ""; lineField.text = ""; noteField.text = ""; icon = 0; submitted = false }
        contentItem: ColumnLayout {
            spacing: 12
            Text { text: "Новый адрес"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Row {
                spacing: 8
                Repeater {
                    model: add.icons
                    delegate: Rectangle {
                        required property string modelData
                        required property int index
                        width: 44; height: 44; radius: 14
                        color: add.icon === index ? Theme.soft2 : Theme.card
                        border.color: add.icon === index ? Theme.brand : Theme.line; border.width: 1.5
                        Text { anchors.centerIn: parent; text: modelData; font.pixelSize: 20 }
                        TapHandler { onTapped: add.icon = index }
                    }
                }
            }
            Field { id: titleField; label: "Название"; placeholder: "Например, Дача"; maximumLength: 30; error: Validator.title(text, 30); showErrors: add.submitted }
            Field { id: lineField; label: "Адрес"; placeholder: "Улица, дом, квартира"; maximumLength: 150; error: Validator.address(text); showErrors: add.submitted }
            Field { id: noteField; label: "Подсказка курьеру"; placeholder: "Подъезд, этаж, домофон"; maximumLength: 120; error: Validator.optional(text, 100); showErrors: add.submitted }
            PrimaryButton {
                Layout.fillWidth: true
                text: "Сохранить"
                onClicked: {
                    add.submitted = true
                    if (!titleField.valid || !lineField.valid || !noteField.valid)
                        return
                    UserData.setAddresses(UserData.addresses.concat([{ title: titleField.text.trim(), icon: add.icons[add.icon],
                                                                         line: lineField.text.trim(), note: noteField.text.trim() }]))
                    add.close()
                }
            }
        }
    }
}
