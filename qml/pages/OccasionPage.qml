import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Подбор по поводу: повод, кому дарим, бюджет — и подходящие букеты (REQ-FUNC-004)
SubPage {
    id: root
    required property Shop shop
    property string occasion: "bday"
    property int recipient: 0
    property int budget: 200
    readonly property ProductListModel list: shop.selection

    readonly property var occasions: [
        { id: "bday", t: "День рождения", e: "🎂", note: "Яркие и нежные букеты, которые поднимут настроение имениннику" },
        { id: "march", t: "8 Марта", e: "💐", note: "Весенние тюльпаны, ромашки и всё, что дарит улыбку" },
        { id: "date", t: "Свидание", e: "💕", note: "Розы и пионы — без слов скажут главное" },
        { id: "sorry", t: "Извинение", e: "🥺", note: "Скромные и милые букеты, которые растопят лёд" },
        { id: "wed", t: "Свадьба", e: "💍", note: "Светлые композиции для самого важного дня" }
    ]
    readonly property var current: occasions.find(o => o.id === occasion) || occasions[0]
    // кому дарим — подсказка флориста
    readonly property var recipients: [
        { t: "Маме", hint: "Мамы чаще всего выбирают пионы и нежные оттенки" },
        { t: "Любимой", hint: "Классика — красные и пудровые розы" },
        { t: "Подруге", hint: "Подойдут яркие миксы и тюльпаны" },
        { t: "Коллеге", hint: "Сдержанно и элегантно: кремовые розы или коробка" }
    ]

    title: "По поводу"

    Component.onCompleted: { list.occasion = occasion; list.maxPrice = budget; list.category = "all"; list.search = "" }
    onOccasionChanged: list.occasion = occasion
    onBudgetChanged: list.maxPrice = budget

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 12

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                Layout.rightMargin: -Theme.gap
                orientation: ListView.Horizontal
                spacing: 8
                clip: true
                model: root.occasions
                delegate: Chip {
                    required property var modelData
                    text: modelData.e + "  " + modelData.t
                    selected: root.occasion === modelData.id
                    onClicked: root.occasion = modelData.id
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 112
                radius: 24
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#d9658f" }
                    GradientStop { position: 1; color: Theme.pink }
                }
                Column {
                    anchors { left: parent.left; right: emoji.left; verticalCenter: parent.verticalCenter; leftMargin: 18; rightMargin: 8 }
                    spacing: 6
                    Text { text: root.current.t; color: "white"; font.pixelSize: 22; font.bold: true }
                    Text { width: parent.width; text: root.current.note; color: "white"; font.pixelSize: 12; wrapMode: Text.WordWrap }
                }
                Text { id: emoji; anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 16 } text: root.current.e; font.pixelSize: 50 }
            }

            Text { text: "Кому дарим?"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: root.recipients
                    delegate: Chip {
                        required property var modelData
                        required property int index
                        text: modelData.t
                        selected: root.recipient === index
                        onClicked: root.recipient = index
                    }
                }
            }
            Text { Layout.fillWidth: true; text: "💡 " + root.recipients[root.recipient].hint; color: Theme.ink; font.pixelSize: 12; wrapMode: Text.WordWrap }

            Text { text: "Бюджет"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: [ { v: 200, t: "Любой" }, { v: 50, t: "до 50 BYN" }, { v: 100, t: "до 100 BYN" }, { v: 150, t: "до 150 BYN" } ]
                    delegate: Chip {
                        required property var modelData
                        text: modelData.t
                        selected: root.budget === modelData.v
                        onClicked: root.budget = modelData.v
                    }
                }
            }

            Text {
                Layout.topMargin: 4
                text: root.list.count > 0 ? "Подобрали " + root.list.count + " " + Theme.plural(root.list.count, "букет", "букета", "букетов") : "В этом бюджете букетов нет — попробуйте другой"
                color: Theme.ink; font.pixelSize: 15; font.bold: true
            }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                rowSpacing: 12; columnSpacing: 12
                Repeater {
                    model: root.list
                    delegate: ProductCard {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        onFavoriteClicked: root.shop.toggleFavorite(productId)
                        onAddClicked: root.shop.addToCart(productId)
                    }
                }
            }
            PrimaryButton {
                Layout.fillWidth: true
                secondary: true
                text: "💐  Собрать свой букет"
                onClicked: Nav.tab(2)
            }
        }
    }
}
