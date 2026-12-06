import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Оформление заказа: получатель, адрес, время, открытка, оплата; затем экран «Заказ принят» (REQ-FUNC-009)
Sheet {
    id: sheet
    required property Shop shop

    property int orderNumber: 0          // 0 — ещё оформляем
    property bool sending: false         // ждём ответа сервера
    property int slot: 0
    property int payment: UserData.payment
    // -1 — «другой адрес»; так же, если сохранённых адресов нет
    property int addressIndex: Math.min(UserData.defaultAddress, UserData.addresses.length - 1)
    // интервалы доставки присылает магазин: по часам работы и тому, что ещё успеют собрать сегодня
    readonly property var slots: shop.info.slots || []
    readonly property string chosenSlot: slots[Math.min(slot, slots.length - 1)] || ""
    property string placedSlot: ""       // интервал принятого заказа — для экрана «Заказ принят»
    readonly property string address: askAddress.checked ? "уточним у получателя"
                                     : addressIndex >= 0 && UserData.addresses[addressIndex] ? UserData.addresses[addressIndex].line
                                                                                             : otherAddress.text.trim()
    property bool submitted: false
    // всё заполнено верно: имя, телефон, адрес (если не «уточнить у получателя»), открытка
    readonly property bool ready: recipient.valid && phone.valid && note.valid
                                  && (askAddress.checked || addressIndex >= 0 || otherAddress.valid)

    Connections {
        target: sheet.shop
        function onOrderFailed(error) {
            sheet.sending = false
            orderError.text = error
        }
        function onOrderPlaced(number) {
            sheet.sending = false
            sheet.orderNumber = number
            UserData.notificationsRead = false
        }
    }

    onOpened: {
        orderNumber = 0
        sending = false
        submitted = false
        payment = UserData.payment
        addressIndex = Math.min(UserData.defaultAddress, UserData.addresses.length - 1)
        slot = 0
        shop.refreshInfo()
    }

    contentItem: Flickable {
        implicitHeight: form.visible ? form.implicitHeight : done.implicitHeight
        contentHeight: implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: form
            visible: sheet.orderNumber === 0
            width: parent.width
            spacing: 12

            Text { text: "Оформление"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Field { id: recipient; label: "Кому"; placeholder: "Имя получателя"; maximumLength: 40; error: Validator.name(text); showErrors: sheet.submitted }
            Field { id: phone; label: "Телефон получателя"; placeholder: "+375 29 123-45-67"; inputHints: Qt.ImhDialableCharactersOnly; maximumLength: 20
                    error: Validator.phone(text); showErrors: sheet.submitted }

            Text { text: "Куда"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                opacity: askAddress.checked ? 0.4 : 1
                enabled: !askAddress.checked
                Repeater {
                    model: UserData.addresses
                    delegate: Chip {
                        required property var modelData
                        required property int index
                        text: modelData.icon + "  " + modelData.title
                        selected: sheet.addressIndex === index
                        onClicked: sheet.addressIndex = index
                    }
                }
                Chip { text: "✎  Другой"; selected: sheet.addressIndex < 0; onClicked: sheet.addressIndex = -1 }
            }
            Text {
                visible: sheet.addressIndex >= 0 && !askAddress.checked
                Layout.fillWidth: true
                text: sheet.addressIndex >= 0 && UserData.addresses[sheet.addressIndex] ? UserData.addresses[sheet.addressIndex].line : ""
                color: Theme.ink; font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Field { id: otherAddress; visible: sheet.addressIndex < 0 && !askAddress.checked; placeholder: "Улица, дом, квартира"; maximumLength: 150
                    error: Validator.address(text); showErrors: sheet.submitted }
            CheckBox {
                id: askAddress
                leftPadding: 0
                text: "Уточнить адрес у получателя"
                contentItem: Text { leftPadding: askAddress.indicator.width + 8; text: askAddress.text; color: Theme.ink; font.pixelSize: 13; verticalAlignment: Text.AlignVCenter }
                indicator: Rectangle {
                    y: (askAddress.height - height) / 2
                    width: 22; height: 22; radius: 7
                    color: askAddress.checked ? Theme.brand : Theme.card
                    border.color: askAddress.checked ? Theme.brand : Theme.soft2; border.width: 1.5
                    Text { anchors.centerIn: parent; visible: askAddress.checked; text: "✓"; color: "white"; font.pixelSize: 13; font.bold: true }
                }
            }

            Text { text: "Когда доставить"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: sheet.slots
                    delegate: Chip {
                        required property string modelData
                        required property int index
                        text: modelData
                        selected: sheet.chosenSlot === modelData
                        onClicked: sheet.slot = index
                    }
                }
            }
            Text {
                visible: sheet.slots.length === 0
                Layout.fillWidth: true; wrapMode: Text.WordWrap
                text: "Нет связи с магазином — время доставки пока неизвестно"
                color: Theme.warn; font.pixelSize: 13
            }

            Field { id: note; label: "Открытка"; placeholder: "Текст открытки (по желанию)"; maximumLength: 250; error: Validator.optional(text, 200); showErrors: sheet.submitted }

            Text { text: "Оплата"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: UserData.paymentNames
                    delegate: Chip {
                        required property string modelData
                        required property int index
                        text: modelData
                        selected: sheet.payment === index
                        onClicked: sheet.payment = index
                    }
                }
            }

            Text { id: orderError; visible: text.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; color: Theme.warn; font.pixelSize: 13; font.bold: true }
            PrimaryButton {
                Layout.fillWidth: true
                Layout.topMargin: 4
                enabled: !sheet.sending
                text: sheet.sending ? "Отправляем заказ…" : "Заказать · " + Theme.money(sheet.shop.cart.total)
                onClicked: {
                    sheet.submitted = true
                    orderError.text = ""
                    if (!sheet.ready) {
                        orderError.text = "Проверьте поля, отмеченные красным"
                        return
                    }
                    if (!sheet.chosenSlot.length) {
                        orderError.text = "Нет связи с магазином — заказ не отправлен"
                        return
                    }
                    sheet.sending = true
                    sheet.placedSlot = sheet.chosenSlot.toLowerCase()
                    sheet.shop.placeOrder(sheet.placedSlot, recipient.text.trim(), sheet.address,
                                          note.text.trim(), UserData.paymentNames[sheet.payment], Validator.normalizedPhone(phone.text))
                }
            }
        }

        // Заказ принят
        ColumnLayout {
            id: done
            visible: sheet.orderNumber > 0
            width: parent.width
            spacing: 10

            Text { Layout.alignment: Qt.AlignHCenter; text: "🎉"; font.pixelSize: 54 }
            Text { Layout.alignment: Qt.AlignHCenter; text: "Заказ №" + sheet.orderNumber + " принят!"; color: Theme.ink; font.pixelSize: 21; font.bold: true }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Доставим " + sheet.placedSlot + (recipient.text.length ? " · для " + recipient.text : "")
                color: Theme.muted; font.pixelSize: 13
            }

            Card {
                Layout.fillWidth: true
                Layout.topMargin: 6
                implicitHeight: statuses.implicitHeight + 24
                Column {
                    id: statuses
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    spacing: 10
                    Repeater {
                        model: ["Заказ принят", "Собираем букет", "Курьер в пути", "Доставлен"]
                        delegate: Row {
                            required property string modelData
                            required property int index
                            spacing: 10
                            Rectangle {
                                width: 22; height: 22; radius: 11
                                color: index === 0 ? Theme.ok : index === 1 ? Theme.pink : Theme.soft
                                Text { anchors.centerIn: parent; text: index === 0 ? "✓" : index + 1; color: index < 2 ? "white" : Theme.muted; font.pixelSize: 11; font.bold: true }
                            }
                            Text { anchors.verticalCenter: parent.verticalCenter; text: modelData; color: index < 2 ? Theme.ink : Theme.muted; font.pixelSize: 14; font.bold: index < 2 }
                        }
                    }
                }
            }

            PrimaryButton {
                Layout.fillWidth: true
                Layout.topMargin: 6
                text: "Следить за заказом"
                onClicked: { sheet.close(); Nav.open("tracking", { orderNumber: sheet.orderNumber }) }
            }
            PrimaryButton {
                Layout.fillWidth: true
                secondary: true
                text: "Готово"
                onClicked: sheet.close()
            }
        }
    }
}
