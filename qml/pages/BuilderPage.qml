import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вкладка «Собрать»: шаги конструктора (REQ-FUNC-005 – REQ-FUNC-007).
// Все правила — в C++ модели BouquetBuilder, здесь только отображение.
Item {
    id: root
    required property BouquetBuilder builder
    required property Shop shop
    signal openCart()

    readonly property var stepTitles: ({
        flowers: "Цветы и количество",
        arrange: "Как расположить цветы?",
        pack: "Во что упаковать?",
        color: "Цвет упаковки"
    })

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.gap
        anchors.topMargin: 12
        spacing: 10

        // Заголовок и номер шага
        RowLayout {
            Layout.fillWidth: true
            Text { text: "Собери свой букет"; color: Theme.ink; font.pixelSize: 20; font.bold: true; Layout.fillWidth: true }
            Rectangle {
                radius: 10; color: Theme.soft
                implicitWidth: stepLabel.implicitWidth + 18; implicitHeight: 24
                Text { id: stepLabel; anchors.centerIn: parent; color: Theme.brand; font.pixelSize: 12; font.bold: true
                       text: "Шаг " + (root.builder.step + 1) + " из " + root.builder.steps.length }
            }
        }

        // Полоска прогресса
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: root.builder.steps.length
                delegate: Rectangle {
                    required property int index
                    Layout.fillWidth: true
                    height: 5; radius: 3
                    color: index <= root.builder.step ? Theme.brand : Theme.soft2
                }
            }
        }

        // Букет сверху: каждый стебель — точка цвета своего цветка, видно расположение
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 196
            radius: Theme.radius
            gradient: Gradient {
                GradientStop { position: 0; color: "#fff3f7" }
                GradientStop { position: 1; color: Theme.soft2 }
            }

            BouquetMosaic {
                visible: root.builder.stems > 0
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -6
                width: parent.height - 34
                height: width
                spec: root.builder.mosaic
            }
            Text {
                visible: root.builder.stems > 0
                anchors { left: parent.left; top: parent.top; margins: 12 }
                text: "↻ поверни пальцем"
                color: Theme.muted; font.pixelSize: 11; font.bold: true
            }
            Text {
                visible: root.builder.stems === 0
                anchors.centerIn: parent
                text: "Добавь цветы —\nздесь будет букет сверху 🌸"
                horizontalAlignment: Text.AlignHCenter
                color: Theme.muted; font.pixelSize: 14; font.bold: true
            }
            Rectangle {
                anchors { left: parent.left; bottom: parent.bottom; margins: 12 }
                width: stemsText.implicitWidth + 20; height: 26; radius: 12
                color: "#e6ffffff"
                Text {
                    id: stemsText
                    anchors.centerIn: parent
                    text: root.builder.stems + " " + Theme.plural(root.builder.stems, "стебель", "стебля", "стеблей")
                    color: Theme.ink; font.pixelSize: 12; font.bold: true
                }
            }
            Rectangle {
                anchors { right: parent.right; bottom: parent.bottom; margins: 12 }
                width: sumColumn.implicitWidth + 22; height: sumColumn.implicitHeight + 12; radius: 14
                color: "#f2ffffff"
                Column {
                    id: sumColumn
                    anchors.centerIn: parent
                    Text { anchors.right: parent.right; text: "Итого"; color: Theme.muted; font.pixelSize: 11; font.bold: true }
                    Text { anchors.right: parent.right; text: root.builder.total + " BYN"; color: Theme.brand; font.pixelSize: 17; font.bold: true }
                }
            }
        }

        Text {
            text: root.stepTitles[root.builder.stepName] || ""
            color: Theme.ink; font.pixelSize: 16; font.bold: true
            Layout.topMargin: 4
        }

        // Содержимое текущего шага
        Loader {
            Layout.fillWidth: true
            Layout.fillHeight: true
            sourceComponent: ({ flowers: flowersStep, arrange: arrangeStep, pack: packStep, color: colorStep })[root.builder.stepName]
        }

        // Назад / Далее
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Button {
                visible: root.builder.step > 0
                text: "Назад"
                onClicked: root.builder.back()
                contentItem: Text { text: parent.text; color: Theme.brand; font.pixelSize: 15; font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { implicitWidth: 104; implicitHeight: 48; radius: 18; color: Theme.soft }
            }
            Button {
                id: nextButton
                Layout.fillWidth: true
                readonly property bool last: root.builder.step === root.builder.steps.length - 1
                property bool added: false
                enabled: root.builder.canGoNext
                text: added ? "В корзине ✓  Перейти" : last ? "В корзину · " + root.builder.total + " BYN" : "Далее"
                onClicked: {
                    if (added) {
                        // букет уже в корзине: открываем её, а конструктор готов к новому букету
                        root.builder.reset()
                        root.openCart()
                    } else if (last) {
                        root.shop.cart.addBouquet(root.builder)
                        added = true
                    } else {
                        root.builder.next()
                    }
                }
                Connections { target: root.builder; function onChanged() { nextButton.added = false } }
                contentItem: Text { text: parent.text; color: "white"; font.pixelSize: 15; font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle {
                    implicitHeight: 48; radius: 18
                    opacity: nextButton.enabled ? 1 : 0.45
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: nextButton.added ? "#8fcfa6" : Theme.pinkLight }
                        GradientStop { position: 1; color: nextButton.added ? "#4e9a6d" : Theme.brand }
                    }
                }
            }
        }
    }

    // ---------- шаг 1: цветы столбиком с количеством ----------
    Component {
        id: flowersStep
        ListView {
            clip: true
            spacing: 8
            model: root.builder.flowers
            Column {
                visible: parent.count === 0
                anchors.centerIn: parent
                width: parent.width
                spacing: 6
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "🌱"; font.pixelSize: 36 }
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Цветов пока нет"; color: Theme.ink; font.pixelSize: 16; font.bold: true }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.shop.api.online ? "Флорист скоро добавит цветы, из которых можно собрать букет."
                                               : "Нет связи с магазином — проверьте интернет."
                    color: Theme.muted; font.pixelSize: 13
                }
            }
            delegate: Column {
                id: flowerRow
                required property int index
                required property string name
                required property int price
                required property bool green
                required property int count
                required property string sprite
                required property string dotColor
                required property bool groupStart
                width: ListView.view.width
                spacing: 6

                Text {
                    visible: flowerRow.groupStart
                    topPadding: 8
                    text: "ЗЕЛЕНЬ И ДЕКОР"; color: Theme.muted; font.pixelSize: 12; font.bold: true
                }
                Card {
                    width: parent.width
                    height: 84
                    selected: flowerRow.count > 0
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 8
                        spacing: 8
                        // настоящее фото цветка в полный рост — то же, что потом встаёт в букет
                        // фото бутона крупным планом — как на витрине
                        Rectangle {
                            Layout.preferredWidth: 72
                            Layout.preferredHeight: 72
                            radius: 16
                            color: "white"
                            RoundedPhoto {
                                anchors.fill: parent
                                radius: parent.radius
                                decodeWidth: 300
                                source: flowerRow.sprite
                            }
                        }
                        Column {
                            Layout.fillWidth: true
                            // точка — так этот цветок выглядит в мозаике букета сверху
                            Row {
                                spacing: 6
                                Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 12; height: 12; radius: 6
                                            color: flowerRow.dotColor; border.color: Qt.darker(flowerRow.dotColor, 1.3) }
                                Text { text: flowerRow.name; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                            }
                            Text { text: flowerRow.price + " BYN за " + (flowerRow.green ? "ветку" : "шт.")
                                   color: Theme.muted; font.pixelSize: 12 }
                        }
                        Stepper {
                            value: flowerRow.count
                            maximum: 51
                            editable: true
                            onIncrement: root.builder.flowers.change(flowerRow.index, 1)
                            onDecrement: root.builder.flowers.change(flowerRow.index, -1)
                            onEdited: (n) => root.builder.flowers.setCount(flowerRow.index, n)
                        }
                    }
                }
            }
        }
    }

    // ---------- шаг 2: расположение (только при 2+ видах цветов) ----------
    Component {
        id: arrangeStep
        GridLayout {
            columns: 2
            rowSpacing: 10; columnSpacing: 10
            Repeater {
                model: [ { id: "mix", t: "Вперемешку", n: "равномерно по букету" },
                         { id: "center", t: "В центре", n: "один вид в середине" },
                         { id: "sides", t: "По сторонам", n: "виды группами" },
                         { id: "rows", t: "Полосами", n: "виды рядами" } ]
                delegate: Card {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 76
                    selected: root.builder.arrangement === modelData.id
                    Column {
                        anchors.centerIn: parent
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.t
                               color: Theme.ink; font.pixelSize: 14; font.bold: true }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.n
                               color: Theme.muted; font.pixelSize: 11 }
                    }
                    TapHandler { onTapped: root.builder.arrangement = modelData.id }
                }
            }
            Item { Layout.fillHeight: true }
        }
    }

    // ---------- шаг 3: упаковка столбиком ----------
    Component {
        id: packStep
        Flickable {
            clip: true
            contentHeight: packColumn.implicitHeight
            ColumnLayout {
                id: packColumn
                width: parent.width
                spacing: 10

                // Бумага: минимум листов по числу стеблей
                Card {
                    visible: root.builder.packs.indexOf("paper") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "paper"
                    implicitHeight: paperBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "paper" }
                    ColumnLayout {
                        id: paperBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 8
                        Text { text: "📜  Бумага"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        Text { text: "2 BYN за лист"; color: Theme.muted; font.pixelSize: 12 }
                        RowLayout {
                            visible: root.builder.pack === "paper"
                            Layout.fillWidth: true
                            Text { text: "Листов бумаги"; color: Theme.ink; font.pixelSize: 13; font.bold: true; Layout.fillWidth: true }
                            Stepper {
                                value: root.builder.sheets
                                minimum: 1; maximum: 12
                                onIncrement: root.builder.sheets = root.builder.sheets + 1
                                onDecrement: root.builder.sheets = root.builder.sheets - 1
                            }
                        }
                        Rectangle {
                            visible: root.builder.pack === "paper"
                            readonly property bool enough: root.builder.sheets >= root.builder.minSheets
                            Layout.fillWidth: true
                            implicitHeight: hint.implicitHeight + 14
                            radius: 12
                            color: enough ? Theme.okSoft : Theme.warnSoft
                            Text {
                                id: hint
                                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 10 }
                                wrapMode: Text.WordWrap
                                font.pixelSize: 12; font.bold: true
                                color: parent.enough ? Theme.ok : Theme.warn
                                text: parent.enough
                                      ? "✓ Нужно минимум " + root.builder.minSheets + " " + Theme.plural(root.builder.minSheets, "лист", "листа", "листов") + " — хватает"
                                      : "✗ Мало листов: нужно минимум " + root.builder.minSheets
                            }
                        }
                    }
                }

                // Корзина: размер подбирается сам
                Card {
                    visible: root.builder.packs.indexOf("basket") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "basket"
                    implicitHeight: basketBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "basket" }
                    ColumnLayout {
                        id: basketBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 4
                        Text { text: "🧺  Корзина"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: "Подойдёт размер " + root.builder.basketSize + " — " + root.builder.basketPrice + " BYN"
                            color: Theme.muted; font.pixelSize: 12
                        }
                    }
                }

                // Коробка: размеры, в которые букет не помещается, недоступны
                Card {
                    visible: root.builder.packs.indexOf("box") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "box"
                    implicitHeight: boxBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "box" }
                    ColumnLayout {
                        id: boxBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 8
                        Text { text: "🎁  Подарочная коробка"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                        RowLayout {
                            visible: root.builder.pack === "box"
                            Layout.fillWidth: true
                            spacing: 6
                            Repeater {
                                model: root.builder.boxes
                                delegate: Card {
                                    required property var modelData
                                    required property int index
                                    Layout.fillWidth: true
                                    implicitHeight: 70
                                    radius: 14
                                    opacity: modelData.fits ? 1 : 0.4
                                    selected: root.builder.boxIndex === index
                                    Column {
                                        anchors.centerIn: parent
                                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.id
                                               color: Theme.ink; font.pixelSize: 15; font.bold: true }
                                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "до " + modelData.maxStems
                                               color: Theme.muted; font.pixelSize: 10 }
                                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.price + " BYN"
                                               color: Theme.brand; font.pixelSize: 11; font.bold: true }
                                    }
                                    TapHandler { onTapped: root.builder.boxIndex = index }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- шаг 4: цвет упаковки ----------
    Component {
        id: colorStep
        GridLayout {
            columns: 4
            rowSpacing: 14
            Repeater {
                model: root.builder.colors
                delegate: Column {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 5
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 46; height: 46; radius: 23
                        color: modelData.color
                        border.width: root.builder.colorIndex === modelData.index ? 3 : 1
                        border.color: root.builder.colorIndex === modelData.index ? Theme.brand : Theme.line
                        TapHandler { onTapped: root.builder.colorIndex = modelData.index }
                    }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.name
                           color: root.builder.colorIndex === modelData.index ? Theme.brand : Theme.muted
                           font.pixelSize: 11; font.bold: true }
                }
            }
            Item { Layout.fillHeight: true; Layout.columnSpan: 4 }
        }
    }
}
