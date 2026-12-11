import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вкладка «Корзина»: букеты, промокод, итог и оформление заказа (REQ-FUNC-008, REQ-FUNC-009)
Item {
    id: root
    required property Shop shop
    signal openTab(int index)
    readonly property CartModel cart: shop.cart

    // строка итога «название … сумма»; good — зелёная выгода (скидка, бесплатная доставка)
    component Line: RowLayout {
        property alias label: l.text
        property alias value: v.text
        property bool good: false
        Layout.fillWidth: true
        Text { id: l; Layout.fillWidth: true; color: Theme.ink; font.pixelSize: 14 }
        Text { id: v; color: parent.good ? Theme.ok : Theme.ink; font.pixelSize: 14; font.bold: parent.good }
    }

    // Пустая корзина
    Column {
        visible: root.cart.count === 0
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.gap
        spacing: 10
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "🧺"; font.pixelSize: 56 }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Корзина пуста"; color: Theme.ink; font.pixelSize: 22; font.bold: true }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "загляни в каталог или собери букет сам"; color: Theme.muted; font.pixelSize: 14 }
        Item { width: 1; height: 8 }
        PrimaryButton { width: parent.width; text: "В каталог"; onClicked: root.openTab(1) }
        PrimaryButton { width: parent.width; secondary: true; text: "Собрать букет"; onClicked: root.openTab(2) }
    }

    Flickable {
        visible: root.cart.count > 0
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 12

            RowLayout {
                Layout.topMargin: 12
                Layout.fillWidth: true
                spacing: 8
                Text { text: "Корзина"; color: Theme.ink; font.pixelSize: 24; font.bold: true }
                Rectangle {
                    width: 24; height: 24; radius: 12; color: Theme.brand
                    Text { anchors.centerIn: parent; text: root.cart.count; color: "white"; font.pixelSize: 12; font.bold: true }
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: "Очистить"; color: Theme.muted; font.pixelSize: 13; font.bold: true
                    TapHandler { onTapped: root.cart.clear() }
                }
            }

            Repeater {
                model: root.cart
                delegate: Card {
                    id: line
                    required property int index
                    required property string title
                    required property string details
                    required property int price
                    required property int quantity

                    required property bool custom
                    required property var preview
                    required property string bgFrom
                    required property string bgTo
                    required property int productId
                    Layout.fillWidth: true
                    implicitHeight: Math.max(108, info.implicitHeight + 24)

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 12
                        Rectangle {
                            Layout.preferredWidth: 84
                            Layout.preferredHeight: 84
                            radius: 16
                            clip: true
                            gradient: Gradient {
                                GradientStop { position: 0; color: line.bgFrom }
                                GradientStop { position: 1; color: line.bgTo }
                            }
                            // картинка букета: свой — как в конструкторе, готовый — из тех же цветов
                            BouquetPreview {
                                anchors.fill: parent
                                photoRadius: 16
                                spec: line.preview
                            }
                            TapHandler {
                                onTapped: {
                                    if (line.custom)
                                        customView.show(line.title, line.details, line.price * line.quantity, (line.preview || {}).photo || "")
                                    else
                                        Nav.open("product", { productId: line.productId })
                                }
                            }
                        }
                        ColumnLayout {
                            id: info
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                spacing: 6
                                Text { text: line.title; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                                Rectangle {
                                    visible: line.custom
                                    width: ownText.implicitWidth + 12; height: 18; radius: 9; color: "#efe7fb"
                                    Text { id: ownText; anchors.centerIn: parent; text: "свой"; color: "#7b5bc4"; font.pixelSize: 10; font.bold: true }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: line.details
                                wrapMode: Text.WordWrap
                                color: Theme.muted; font.pixelSize: 11
                            }
                            RowLayout {
                                Layout.topMargin: 4
                                Text {
                                    Layout.fillWidth: true
                                    text: line.price * line.quantity + " BYN"
                                    color: Theme.brand; font.pixelSize: 16; font.bold: true
                                }
                                Image {
                                    Layout.preferredWidth: 20; Layout.preferredHeight: 20
                                    sourceSize: Qt.size(40, 40)
                                    source: "qrc:/qt/qml/FlowerBox/resources/icons/trash.svg"
                                    TapHandler { onTapped: root.cart.remove(line.index) }
                                }
                                Stepper {
                                    value: line.quantity
                                    minimum: 1; maximum: 20
                                    onIncrement: root.cart.change(line.index, 1)
                                    onDecrement: root.cart.change(line.index, -1)
                                }
                            }
                        }
                    }
                }
            }

            // Промокод
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Rectangle {
                    Layout.fillWidth: true
                    height: 46; radius: 16
                    color: Theme.card
                    border.color: Theme.pink; border.width: 1.5
                    TextField {
                        id: promoField
                        anchors.fill: parent
                        leftPadding: 16
                        placeholderText: "ПРОМОКОД"
                        placeholderTextColor: Theme.muted
                        color: Theme.ink
                        font.pixelSize: 15; font.bold: true
                        font.capitalization: Font.AllUppercase
                        background: null
                        maximumLength: 20
                        onTextEdited: promoHint.error = ""
                        onAccepted: apply.clicked()
                    }
                }
                PrimaryButton {
                    id: apply
                    secondary: true
                    implicitHeight: 46
                    text: "Применить"
                    onClicked: {
                        promoHint.error = Validator.promo(promoField.text)
                        if (!promoHint.error.length)
                            root.cart.applyPromo(promoField.text)
                    }
                }
            }
            Text {
                id: promoHint
                property string error: ""
                Layout.topMargin: -6
                Layout.leftMargin: 4
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: 12; font.bold: true
                color: error.length ? Theme.warn : root.cart.promo.length > 0 ? Theme.ok : Theme.muted
                text: error.length ? "⚠ " + error
                    : root.cart.promo.length > 0 ? "✓ Промокод " + root.cart.promo + ": скидка " + root.cart.promoPercent + "% — " + Theme.money(root.cart.discount)
                    : "Есть промокод? Введите его здесь"
            }

            // Итог
            Card {
                Layout.fillWidth: true
                implicitHeight: totals.implicitHeight + 28
                ColumnLayout {
                    id: totals
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    spacing: 8

                    Line { label: "Товары"; value: Theme.money(root.cart.goods) }
                    Line {
                        visible: root.cart.discount > 0
                        label: "Скидка " + root.cart.promoPercent + "% по " + root.cart.promo
                        value: "−" + Theme.money(root.cart.discount)
                        good: true
                    }
                    Line {
                        label: "Доставка"
                        value: root.cart.delivery > 0 ? root.cart.delivery + " BYN" : "бесплатно"
                        good: root.cart.delivery === 0
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.soft2 }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { Layout.fillWidth: true; text: "Итого"; color: Theme.ink; font.pixelSize: 17; font.bold: true }
                        Text { text: Theme.money(root.cart.total); color: Theme.ink; font.pixelSize: 17; font.bold: true }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: root.cart.toFreeDelivery > 0
                              ? "До бесплатной доставки ещё " + root.cart.toFreeDelivery + " BYN"
                              : "Доставка бесплатная 🎉"
                        color: Theme.muted; font.pixelSize: 12; font.bold: true
                    }
                    Rectangle {
                        visible: root.cart.toFreeDelivery > 0
                        Layout.fillWidth: true
                        height: 6; radius: 3; color: Theme.soft
                        Rectangle {
                            width: parent.width * (1 - root.cart.toFreeDelivery / 100)
                            height: parent.height; radius: 3; color: Theme.pink
                        }
                    }
                }
            }

            PrimaryButton {
                Layout.fillWidth: true
                implicitHeight: 54
                text: "Оформить заказ · " + Theme.money(root.cart.total)
                onClicked: checkout.open()
            }
        }
    }

    CheckoutSheet {
        id: checkout
        shop: root.shop
    }

    // Просмотр полного сгенерированного фото своего букета из корзины
    Sheet {
        id: customView
        property string bouquetTitle: ""
        property string bouquetDetails: ""
        property int bouquetSum: 0
        property string photoUrl: ""
        function show(t, d, s, p) {
            bouquetTitle = t; bouquetDetails = d; bouquetSum = s; photoUrl = p
            open()
        }
        contentItem: ColumnLayout {
            spacing: 12
            Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: customView.bouquetTitle; color: Theme.ink; font.pixelSize: 19; font.bold: true }
            Rectangle {
                visible: customView.photoUrl.length > 0
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(root.width - 56, 296)
                Layout.preferredHeight: Layout.preferredWidth
                radius: 22; color: "#f4f2f0"; border.color: Theme.line
                RoundedPhoto { anchors.fill: parent; radius: 22; decodeWidth: 720; source: customView.photoUrl }
            }
            Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; text: customView.bouquetDetails; color: Theme.muted; font.pixelSize: 13 }
            Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: customView.bouquetSum + " BYN"; color: Theme.brand; font.pixelSize: 18; font.bold: true }
            PrimaryButton { Layout.fillWidth: true; secondary: true; text: "Закрыть"; onClicked: customView.close() }
        }
    }
}
