import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import FlowerBox

// Отслеживание заказа: карта с курьером, этапы, фото от флориста, курьер, детали (REQ-FUNC-010)
Rectangle {
    id: root
    required property Shop shop
    required property int orderNumber
    readonly property var order: { shop.orders; return shop.order(orderNumber) }
    readonly property int stage: UserData.orderStage(order)
    readonly property bool cancelled: stage === UserData.cancelled
    readonly property string shopPhone: shop.info.phone || ""
    property bool cancelling: false
    property string actionError: ""

    color: Theme.page

    // подтверждение отмены: случайное нажатие заказ не отменяет
    Sheet {
        id: cancelSheet
        contentItem: ColumnLayout {
            spacing: 10
            Text { text: "Отменить заказ № " + root.orderNumber + "?"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: Theme.muted; font.pixelSize: 13
                   text: "Флорист ещё не собрал букет, поэтому заказ можно отменить. Вернуть его потом нельзя — придётся оформить заново." }
            PrimaryButton {
                Layout.fillWidth: true
                Layout.topMargin: 6
                text: "Да, отменить"
                onClicked: {
                    cancelSheet.close()
                    root.cancelling = true
                    root.actionError = ""
                    root.shop.cancelOrder(root.orderNumber)
                }
            }
            PrimaryButton { Layout.fillWidth: true; secondary: true; text: "Не отменять"; onClicked: cancelSheet.close() }
        }
    }

    Connections {
        target: root.shop
        function onOrderCancelled(ok, error) {
            root.cancelling = false
            root.actionError = ok ? "" : error
        }
    }

    // Карта: улицы, парк, маршрут от магазина к получателю
    Rectangle {
        id: map
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 300
        color: "#f3eef0"
        clip: true

        Repeater {
            model: [ [20, 30, 90, 70], [130, 30, 80, 70], [230, 20, 70, 50], [20, 130, 90, 80], [130, 130, 70, 80], [300, 90, 80, 60], [20, 230, 120, 60] ]
            Rectangle { required property var modelData; x: modelData[0]; y: modelData[1]; width: modelData[2]; height: modelData[3]; radius: 8; color: "white" }
        }
        Rectangle { x: 230; y: 140; width: 130; height: 110; radius: 18; color: "#d8eedd"
            Repeater { model: [[30, 30], [80, 60], [50, 80]]
                Rectangle { required property var modelData; x: modelData[0]; y: modelData[1]; width: 22; height: 22; radius: 11; color: "#a9d3b5" } } }

        Shape {
            anchors.fill: parent
            ShapePath {
                strokeColor: Theme.brand; strokeWidth: 4; fillColor: "transparent"
                strokeStyle: ShapePath.DashLine; dashPattern: [2, 1.5]
                startX: 60; startY: 250
                PathLine { x: 120; y: 250 }
                PathLine { x: 120; y: 115 }
                PathLine { x: 215; y: 115 }
                PathLine { x: 215; y: 75 }
                PathLine { x: 330; y: 75 }
                PathLine { x: 330; y: 40 }
            }
        }
        // магазин
        Rectangle { x: 44; y: 234; width: 32; height: 32; radius: 16; color: "white"; border.color: Theme.pink; border.width: 3
            Text { anchors.centerIn: parent; text: "🌸"; font.pixelSize: 15 } }
        // получатель
        Text { x: 316; y: 6; text: "📍"; font.pixelSize: 30 }
        // курьер движется по маршруту, пока заказ в пути
        Rectangle {
            readonly property real t: root.stage < 2 || root.cancelled ? 0 : root.stage > 2 ? 1 : UserData.routeProgress(root.order)
            readonly property var pts: [[60, 250], [120, 250], [120, 115], [215, 115], [215, 75], [330, 75], [330, 40]]
            readonly property var pos: {
                // точка на ломаной на доле пути t
                let total = 0, seg = []
                for (let i = 1; i < pts.length; ++i) { const d = Math.abs(pts[i][0] - pts[i-1][0]) + Math.abs(pts[i][1] - pts[i-1][1]); seg.push(d); total += d }
                let left = t * total
                for (let i = 1; i < pts.length; ++i) {
                    if (left <= seg[i-1]) { const k = left / seg[i-1]; return [pts[i-1][0] + (pts[i][0] - pts[i-1][0]) * k, pts[i-1][1] + (pts[i][1] - pts[i-1][1]) * k] }
                    left -= seg[i-1]
                }
                return pts[pts.length - 1]
            }
            visible: root.stage >= 2 && !root.cancelled
            x: pos[0] - 18; y: pos[1] - 18
            width: 36; height: 36; radius: 18
            color: "white"; border.color: Theme.brand; border.width: 3
            Text { anchors.centerIn: parent; text: "🛵"; font.pixelSize: 17 }
            Behavior on x { NumberAnimation { duration: 800 } }
            Behavior on y { NumberAnimation { duration: 800 } }
        }

        Rectangle {
            x: Theme.gap; y: 14
            width: 42; height: 42; radius: 21; color: "white"
            Text { anchors.centerIn: parent; anchors.horizontalCenterOffset: -1; text: "‹"; color: Theme.brand; font.pixelSize: 28; font.bold: true }
            TapHandler { onTapped: Nav.back() }
        }
        Rectangle {
            x: Theme.gap + 52; y: 18
            width: num.implicitWidth + 24; height: 34; radius: 17; color: "white"
            Text { id: num; anchors.centerIn: parent; text: "Заказ № " + root.orderNumber; color: Theme.ink; font.pixelSize: 14; font.bold: true }
        }
    }

    Flickable {
        anchors { left: parent.left; right: parent.right; top: map.bottom; bottom: parent.bottom; topMargin: -40 }
        contentHeight: column.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 12

            // Когда приедет
            Card {
                Layout.fillWidth: true
                implicitHeight: eta.implicitHeight + 30
                ColumnLayout {
                    id: eta
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 16 }
                    spacing: 8
                    Text {
                        text: root.cancelled ? "Заказ отменён" : root.stage === 3 ? "Заказ вручён" : root.stage === 2 ? "Курьер приедет через"
                              : root.stage === 1 ? "Букет собран, ждёт курьера" : "Флорист собирает букет"
                        color: Theme.muted; font.pixelSize: 13
                    }
                    Text {
                        visible: root.stage === 2
                        text: UserData.minutesLeft(root.order) + " " + Theme.plural(UserData.minutesLeft(root.order), "минуту", "минуты", "минут")
                        color: Theme.brand; font.pixelSize: 26; font.bold: true
                    }
                    Text {
                        visible: root.stage !== 2
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        text: root.cancelled ? "Букет не привезут, платить ничего не нужно"
                              : root.stage === 3 ? "Спасибо, что выбрали FlowerBox 💐" : "Доставка: " + (root.order.slot || "сегодня")
                        color: Theme.ink; font.pixelSize: 16; font.bold: true
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !root.cancelled
                        spacing: 6
                        Repeater {
                            model: UserData.stageNames
                            delegate: ColumnLayout {
                                required property string modelData
                                required property int index
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                spacing: 4
                                Rectangle { Layout.fillWidth: true; height: 5; radius: 3; color: index <= root.stage ? Theme.brand : Theme.soft2 }
                                Text { Layout.alignment: Qt.AlignHCenter; text: modelData; color: index <= root.stage ? Theme.brand : Theme.muted; font.pixelSize: 11; font.bold: true }
                            }
                        }
                    }
                }
            }

            // Что заказано и связь с магазином
            Card {
                Layout.fillWidth: true
                implicitHeight: 116
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 12
                    Rectangle {
                        Layout.preferredWidth: 90; Layout.preferredHeight: 90
                        radius: 16; color: Theme.soft; clip: true
                        BouquetPreview { anchors.fill: parent; photoRadius: 16; spec: root.order.preview || ({}) }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Text { text: "Ваш букет"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        Text {
                            Layout.fillWidth: true; wrapMode: Text.WordWrap
                            text: root.cancelled ? "Заказ отменён" : root.stage === 0 ? "Флорист скоро начнёт собирать букет"
                                : root.stage === 1 ? "Букет собран и ждёт курьера" : root.stage === 2 ? "Курьер везёт букет" : "Букет вручён"
                            color: Theme.muted; font.pixelSize: 12
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 6
                            Chip { text: "💬 Написать"; implicitHeight: 32; onClicked: Nav.open("support", {}) }
                            // звонок — если магазин указал телефон в панели
                            Chip { visible: root.shopPhone.length > 0; text: "📞 Позвонить"; implicitHeight: 32
                                   onClicked: Qt.openUrlExternally("tel:" + root.shopPhone) }
                        }
                    }
                }
            }

            // Отмена, пока букет не начали собирать; повтор — когда заказ закончен
            PrimaryButton {
                visible: root.stage >= 3
                Layout.fillWidth: true
                text: "Повторить заказ"
                onClicked: {
                    const added = root.shop.repeatOrder(root.orderNumber)
                    if (added > 0) {
                        Nav.back()
                        Nav.tab(3)
                    } else {
                        root.actionError = "Этих букетов больше нет в продаже"
                    }
                }
            }
            PrimaryButton {
                visible: root.stage === 0 && root.order.remote === true
                Layout.fillWidth: true
                secondary: true
                enabled: !root.cancelling
                text: root.cancelling ? "Отменяем…" : "Отменить заказ"
                onClicked: cancelSheet.open()
            }
            Text {
                visible: root.stage === 0
                Layout.fillWidth: true; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter
                text: "Отменить можно, пока флорист не собрал букет"
                color: Theme.muted; font.pixelSize: 12
            }
            Text {
                visible: root.actionError.length > 0
                Layout.fillWidth: true; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter
                text: root.actionError
                color: Theme.warn; font.pixelSize: 13; font.bold: true
            }

            // Детали заказа
            Card {
                Layout.fillWidth: true
                implicitHeight: details.implicitHeight + 28
                GridLayout {
                    id: details
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    columns: 2
                    rowSpacing: 8
                    Text { text: "Получатель"; color: Theme.muted; font.pixelSize: 13 }
                    Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignRight; text: root.order.recipient || "—"; color: Theme.ink; font.pixelSize: 13; font.bold: true }
                    Text { text: "Адрес"; color: Theme.muted; font.pixelSize: 13 }
                    Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignRight; text: root.order.address || "—"; color: Theme.ink; font.pixelSize: 13; font.bold: true; wrapMode: Text.WordWrap }
                    Text { text: "Состав"; color: Theme.muted; font.pixelSize: 13 }
                    Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignRight; text: root.order.title + " · " + Theme.money(root.order.total); color: Theme.ink; font.pixelSize: 13; font.bold: true; wrapMode: Text.WordWrap }
                }
            }
        }
    }
}
