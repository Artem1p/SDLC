import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вкладка «Собрать»: шаги конструктора (REQ-FUNC-005 – REQ-FUNC-007).
// Все правила — в C++ модели BouquetBuilder, здесь только отображение.
Item {
    id: root
    required property BouquetBuilder builder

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

        // Итог: стебли и сумма
        Rectangle {
            Layout.fillWidth: true
            height: 64; radius: Theme.radius
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "white" }
                GradientStop { position: 1; color: Theme.soft }
            }
            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                Text {
                    Layout.fillWidth: true
                    text: root.builder.stems + " " + Theme.plural(root.builder.stems, "стебель", "стебля", "стеблей")
                    color: Theme.ink; font.pixelSize: 15; font.bold: true
                }
                Column {
                    Text { anchors.right: parent.right; text: "Итого"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
                    Text { anchors.right: parent.right; text: root.builder.total + " BYN"; color: Theme.brand; font.pixelSize: 20; font.bold: true }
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
                text: added ? "Букет в корзине ✓" : last ? "В корзину · " + root.builder.total + " BYN" : "Далее"
                onClicked: last ? added = true : root.builder.next()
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
            delegate: Column {
                id: flowerRow
                required property int index
                required property string name
                required property int price
                required property bool green
                required property int count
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
                    height: 56
                    selected: flowerRow.count > 0
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 8
                        spacing: 10
                        Rectangle { width: 34; height: 34; radius: 17; color: flowerRow.dotColor; border.color: Theme.line }
                        Column {
                            Layout.fillWidth: true
                            Text { text: flowerRow.name; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                            Text { text: flowerRow.price + " BYN за " + (flowerRow.green ? "ветку" : "шт.")
                                   color: Theme.muted; font.pixelSize: 12 }
                        }
                        Stepper {
                            value: flowerRow.count
                            maximum: 51
                            onIncrement: root.builder.flowers.change(flowerRow.index, 1)
                            onDecrement: root.builder.flowers.change(flowerRow.index, -1)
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
                         { id: "rows", t: "Ярусами", n: "один вид выше" } ]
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
                model: Theme.packColors
                delegate: Column {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 5
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 46; height: 46; radius: 23
                        color: modelData.color
                        border.width: root.builder.colorIndex === index ? 3 : 1
                        border.color: root.builder.colorIndex === index ? Theme.brand : Theme.line
                        TapHandler { onTapped: root.builder.colorIndex = index }
                    }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.name
                           color: root.builder.colorIndex === index ? Theme.brand : Theme.muted
                           font.pixelSize: 11; font.bold: true }
                }
            }
            Item { Layout.fillHeight: true; Layout.columnSpan: 4 }
        }
    }
}
