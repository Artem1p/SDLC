import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Уведомления: заказы, напоминания о датах, акции (REQ-FUNC-011)
SubPage {
    id: root
    required property Shop shop
    property string filter: "all"

    // Лента собирается из текущих заказов, важных дат и акций
    readonly property var items: {
        const list = []
        for (const o of shop.orders) {
            const st = UserData.orderStage(o)
            if (!o.created || st >= 3)
                continue
            if (st === 2)
                list.push({ kind: "orders", today: true, icon: "🛵", title: "Курьер уже в пути",
                            text: "Заказ № " + o.number + " приедет через " + UserData.minutesLeft(o) + " мин. Следите на карте",
                            button: "Отследить", go: "tracking", args: { orderNumber: o.number } })
            if (st >= 1)
                list.push({ kind: "orders", today: true, icon: "💐", title: "Букет собран",
                            text: "«" + o.title + "» готов — скоро передадим курьеру",
                            button: "Отследить", go: "tracking", args: { orderNumber: o.number } })
            list.push({ kind: "orders", today: true, icon: "✅", title: "Заказ № " + o.number + " принят",
                        text: "Доставим " + o.slot + ". Сообщим, когда букет будет готов",
                        button: "Отследить", go: "tracking", args: { orderNumber: o.number } })
        }
        for (const d of UserData.dates) {
            const left = Theme.daysUntil(d.month, d.day)
            if (d.on && /^(сегодня|завтра|через [1-7] д)/.test(left))
                list.push({ kind: "dates", today: true, icon: "🎂", title: left[0].toUpperCase() + left.slice(1) + " — " + d.what + ": " + d.who,
                            text: "Закажите заранее — доставим точно в срок",
                            button: "Подобрать букет", go: "occasion", args: { occasion: d.what === "8 Марта" ? "march" : d.what === "годовщина" ? "date" : "bday" } })
        }
        // акции — только настоящие: скидки и новинки из каталога, которые выставил флорист
        shop.catalog.count
        for (const p of shop.promos())
            list.push({ kind: "promo", today: false, icon: p.oldPrice > 0 ? "🌸" : "✨",
                        title: p.oldPrice > 0 ? "Скидка −" + Math.round((p.oldPrice - p.price) * 100 / p.oldPrice) + "% на «" + p.name + "»" : "Новинка: «" + p.name + "»",
                        text: p.oldPrice > 0 ? p.price + " BYN вместо " + p.oldPrice + " BYN" : p.details,
                        button: "Смотреть", go: "product", args: { productId: p.productId } })
        return list
    }
    readonly property var shown: items.filter(i => filter === "all" || i.kind === filter)

    title: "Уведомления"
    action: "Прочитать все"
    onActionClicked: UserData.notificationsRead = true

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

            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: [ { id: "all", t: "Все" }, { id: "orders", t: "Заказы" }, { id: "dates", t: "Напоминания" }, { id: "promo", t: "Акции" } ]
                    delegate: Chip {
                        required property var modelData
                        text: modelData.t
                        selected: root.filter === modelData.id
                        onClicked: root.filter = modelData.id
                    }
                }
            }

            Repeater {
                model: root.shown
                delegate: ColumnLayout {
                    id: entry
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 8
                    // подзаголовок перед первой записью группы
                    Text {
                        visible: entry.index === 0 || root.shown[entry.index - 1].today !== entry.modelData.today
                        Layout.topMargin: 6
                        text: entry.modelData.today ? "СЕГОДНЯ" : "РАНЕЕ"
                        color: Theme.muted; font.pixelSize: 12; font.bold: true
                    }
                    Card {
                        Layout.fillWidth: true
                        implicitHeight: row.implicitHeight + 28
                        color: entry.modelData.today && !UserData.notificationsRead ? "#fff0f5" : Theme.card
                        RowLayout {
                            id: row
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12
                            Rectangle {
                                Layout.alignment: Qt.AlignTop
                                width: 42; height: 42; radius: 14; color: Theme.soft
                                Text { anchors.centerIn: parent; text: entry.modelData.icon; font.pixelSize: 20 }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Text { Layout.fillWidth: true; text: entry.modelData.title; color: Theme.ink; font.pixelSize: 14; font.bold: true; wrapMode: Text.WordWrap }
                                Text { Layout.fillWidth: true; text: entry.modelData.text; color: Theme.ink; font.pixelSize: 13; wrapMode: Text.WordWrap; opacity: 0.85 }
                                Text { visible: !!entry.modelData.when; text: entry.modelData.when || ""; color: Theme.muted; font.pixelSize: 11 }
                                Rectangle {
                                    visible: entry.modelData.button.length > 0
                                    Layout.topMargin: 4
                                    width: btn.implicitWidth + 24; height: 30; radius: 12; color: Theme.brand
                                    Text { id: btn; anchors.centerIn: parent; text: entry.modelData.button; color: "white"; font.pixelSize: 12; font.bold: true }
                                    TapHandler { onTapped: Nav.open(entry.modelData.go, entry.modelData.args) }
                                }
                            }
                            Rectangle {
                                visible: entry.modelData.today && !UserData.notificationsRead
                                Layout.alignment: Qt.AlignTop
                                width: 8; height: 8; radius: 4; color: Theme.pinkLight
                            }
                        }
                    }
                }
            }
            Text {
                visible: root.shown.length === 0
                Layout.fillWidth: true
                Layout.topMargin: 30
                horizontalAlignment: Text.AlignHCenter
                text: "Здесь пока пусто"
                color: Theme.muted; font.pixelSize: 14
            }
        }
    }
}
