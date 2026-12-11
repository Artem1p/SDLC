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
    property bool preferMosaicTop: false
    readonly property bool showGeneratedInTop: root.builder.generatedPhoto.length > 0 && !preferMosaicTop

    readonly property var stepTitles: ({
        flowers: "Цветы и количество",
        arrange: "Как расположить цветы?",
        pack: "Во что упаковать?",
        color: root.builder.pack === "box" ? "Вид и цвет коробки"
             : root.builder.pack === "basket" ? "Вид и цвет корзины"
             : "Вид и цвет бумаги"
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
                visible: root.builder.stems > 0 && !root.showGeneratedInTop
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -6
                width: parent.height - 34
                height: width
                spec: root.builder.mosaic
            }
            RoundedPhoto {
                visible: root.showGeneratedInTop
                anchors.centerIn: parent
                width: parent.height - 20
                height: width
                radius: 18
                decodeWidth: 600
                source: root.builder.generatedPhoto
                TapHandler { onTapped: photoSheet.openExisting() }
            }
            Text {
                visible: root.builder.stems > 0 && !root.showGeneratedInTop
                anchors { left: parent.left; top: parent.top; margins: 12 }
                text: "↻ поверни пальцем"
                color: Theme.muted; font.pixelSize: 11; font.bold: true
            }
            Rectangle {
                visible: root.builder.generatedPhoto.length > 0
                anchors { right: parent.right; top: parent.top; margins: 10 }
                width: toggleViewLbl.implicitWidth + 18; height: 26; radius: 13
                color: "#ebffffff"
                border.color: Theme.pink
                Text {
                    id: toggleViewLbl
                    anchors.centerIn: parent
                    text: root.preferMosaicTop ? "📸 Фото букета" : "◉ Вид сверху"
                    color: Theme.brand; font.pixelSize: 11; font.bold: true
                }
                TapHandler { onTapped: root.preferMosaicTop = !root.preferMosaicTop }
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
                        photoSheet.generateAndAdd()
                    } else {
                        root.builder.next()
                    }
                }
                Connections {
                    target: root.builder
                    function onChanged() {
                        nextButton.added = false
                        root.preferMosaicTop = false
                    }
                }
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

    // Горизонтальная лента реальных фото видов и цветов внутри выбранной карточки упаковки
    Component {
        id: inlineVariantStrip
        ColumnLayout {
            spacing: 6
            Text {
                text: root.builder.pack === "box" ? "Вид и цвет коробки:"
                    : root.builder.pack === "basket" ? "Вид и плетение корзины:"
                    : "Вид и фактура бумаги:"
                color: Theme.muted; font.pixelSize: 12; font.bold: true
            }
            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: 126
                orientation: ListView.Horizontal
                spacing: 8
                clip: true
                model: root.builder.colors
                delegate: Rectangle {
                    id: miniVar
                    required property var modelData
                    readonly property bool chosen: root.builder.colorIndex === modelData.index
                    width: 118
                    height: 124
                    radius: 14
                    color: chosen ? "#fff5f8" : "white"
                    border.width: chosen ? 2 : 1
                    border.color: chosen ? Theme.brand : Theme.line

                    Column {
                        anchors.fill: parent
                        anchors.margins: 5
                        spacing: 4

                        Item {
                            width: parent.width
                            height: 76
                            RoundedPhoto {
                                anchors.fill: parent
                                radius: 10
                                decodeWidth: 260
                                source: miniVar.modelData.photo
                            }
                            Rectangle {
                                visible: miniVar.chosen
                                anchors { right: parent.right; top: parent.top; margins: 4 }
                                width: 20; height: 20; radius: 10
                                color: Theme.brand
                                Text { anchors.centerIn: parent; text: "✓"; color: "white"; font.pixelSize: 11; font.bold: true }
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 4
                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 9; height: 9; radius: 4.5
                                color: miniVar.modelData.color
                                border.color: Qt.darker(miniVar.modelData.color, 1.25)
                            }
                            Text {
                                width: parent.width - 13
                                text: miniVar.modelData.title
                                elide: Text.ElideRight
                                color: miniVar.chosen ? Theme.brand : Theme.ink
                                font.pixelSize: 11; font.bold: true
                            }
                        }

                        Text {
                            width: parent.width
                            text: miniVar.modelData.kind
                            elide: Text.ElideRight
                            color: Theme.muted
                            font.pixelSize: 10
                        }
                    }

                    TapHandler { onTapped: root.builder.colorIndex = miniVar.modelData.index }
                }
            }
        }
    }

    // ---------- шаг 3: упаковка столбиком с реальными фото ----------
    Component {
        id: packStep
        Flickable {
            clip: true
            contentHeight: packColumn.implicitHeight + 8
            boundsBehavior: Flickable.StopAtBounds
            ColumnLayout {
                id: packColumn
                width: parent.width
                spacing: 10

                // Бумага: реальное фото, минимум листов по числу стеблей + лента видов бумаги
                Card {
                    visible: root.builder.packs.indexOf("paper") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "paper"
                    implicitHeight: paperBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "paper" }
                    ColumnLayout {
                        id: paperBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 76
                                Layout.preferredHeight: 76
                                radius: 16
                                color: "white"
                                border.color: Theme.line
                                RoundedPhoto {
                                    anchors.fill: parent
                                    radius: 16
                                    decodeWidth: 260
                                    source: root.builder.packPhoto("paper")
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text { text: "Бумага и плёнка"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: "Матовая, глянцевая, калька, жатая тишью и крафт"
                                    color: Theme.muted; font.pixelSize: 12
                                }
                                Text { text: "2 BYN за лист"; color: Theme.brand; font.pixelSize: 12; font.bold: true }
                            }
                        }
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
                        Loader {
                            active: root.builder.pack === "paper"
                            visible: active
                            Layout.fillWidth: true
                            sourceComponent: inlineVariantStrip
                        }
                    }
                }

                // Подарочная коробка: реальное фото, размеры S/M/L/XL + лента видов коробок
                Card {
                    visible: root.builder.packs.indexOf("box") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "box"
                    implicitHeight: boxBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "box" }
                    ColumnLayout {
                        id: boxBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 76
                                Layout.preferredHeight: 76
                                radius: 16
                                color: "white"
                                border.color: Theme.line
                                RoundedPhoto {
                                    anchors.fill: parent
                                    radius: 16
                                    decodeWidth: 260
                                    source: root.builder.packPhoto("box")
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text { text: "Подарочная коробка"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: "Шляпные с бантом, бархатные цилиндры, квадратные и сумочки"
                                    color: Theme.muted; font.pixelSize: 12
                                }
                                Text { text: "от 20 BYN по размеру букета"; color: Theme.brand; font.pixelSize: 12; font.bold: true }
                            }
                        }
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
                                    implicitHeight: 68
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
                        Loader {
                            active: root.builder.pack === "box"
                            visible: active
                            Layout.fillWidth: true
                            sourceComponent: inlineVariantStrip
                        }
                    }
                }

                // Корзина: реальное фото, автоподбор размера + лента видов корзин
                Card {
                    visible: root.builder.packs.indexOf("basket") >= 0
                    Layout.fillWidth: true
                    selected: root.builder.pack === "basket"
                    implicitHeight: basketBody.implicitHeight + 24
                    TapHandler { onTapped: root.builder.pack = "basket" }
                    ColumnLayout {
                        id: basketBody
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Rectangle {
                                Layout.preferredWidth: 76
                                Layout.preferredHeight: 76
                                radius: 16
                                color: "white"
                                border.color: Theme.line
                                RoundedPhoto {
                                    anchors.fill: parent
                                    radius: 16
                                    decodeWidth: 260
                                    source: root.builder.packPhoto("basket")
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text { text: "Плетёная корзина"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: "Ивовая лоза, белёное лукошко, ротанг и деревянное кашпо"
                                    color: Theme.muted; font.pixelSize: 12
                                }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: "Размер " + root.builder.basketSize + " — " + root.builder.basketPrice + " BYN"
                                    color: Theme.brand; font.pixelSize: 12; font.bold: true
                                }
                            }
                        }
                        Loader {
                            active: root.builder.pack === "basket"
                            visible: active
                            Layout.fillWidth: true
                            sourceComponent: inlineVariantStrip
                        }
                    }
                }
            }
        }
    }

    // ---------- шаг 4: галерея реальных фото видов и цветов выбранной упаковки ----------
    Component {
        id: colorStep
        ColumnLayout {
            id: colorRoot
            property string groupFilter: "Все"
            readonly property var filteredColors: root.builder.colors.filter(
                c => colorRoot.groupFilter === "Все" || c.group === colorRoot.groupFilter)

            Connections {
                target: root.builder
                function onChanged() {
                    if (root.builder.kindGroups.indexOf(colorRoot.groupFilter) < 0)
                        colorRoot.groupFilter = "Все"
                }
            }

            spacing: 8

            // Фильтр по виду/фактуре (например: Все · Матовая · Глянцевая · Калька и тишью · Крафт)
            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                orientation: ListView.Horizontal
                spacing: 6
                clip: true
                model: root.builder.kindGroups
                delegate: Chip {
                    required property string modelData
                    text: modelData
                    implicitHeight: 32
                    selected: colorRoot.groupFilter === modelData
                    onClicked: colorRoot.groupFilter = modelData
                }
            }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentHeight: variantGrid.implicitHeight + 8
                boundsBehavior: Flickable.StopAtBounds

                GridLayout {
                    id: variantGrid
                    width: parent.width
                    columns: 2
                    rowSpacing: 10
                    columnSpacing: 10

                    Repeater {
                        model: colorRoot.filteredColors
                        delegate: Card {
                            id: varCard
                            required property var modelData
                            readonly property bool chosen: root.builder.colorIndex === modelData.index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: 168
                            selected: chosen

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 6

                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 108

                                    RoundedPhoto {
                                        anchors.fill: parent
                                        radius: 14
                                        decodeWidth: 360
                                        source: varCard.modelData.photo
                                    }

                                    // Плашка вида/фактуры поверх фото
                                    Rectangle {
                                        anchors { left: parent.left; bottom: parent.bottom; margins: 6 }
                                        width: Math.min(parent.width - 12, kindText.implicitWidth + 14)
                                        height: 20
                                        radius: 10
                                        color: "#ebffffff"
                                        Text {
                                            id: kindText
                                            anchors.centerIn: parent
                                            width: parent.width - 10
                                            horizontalAlignment: Text.AlignHCenter
                                            elide: Text.ElideRight
                                            text: varCard.modelData.kind
                                            color: Theme.ink
                                            font.pixelSize: 10
                                            font.bold: true
                                        }
                                    }

                                    // Отметка выбранного варианта
                                    Rectangle {
                                        visible: varCard.chosen
                                        anchors { right: parent.right; top: parent.top; margins: 6 }
                                        width: 24; height: 24; radius: 12
                                        color: Theme.brand
                                        Text { anchors.centerIn: parent; text: "✓"; color: "white"; font.pixelSize: 13; font.bold: true }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6
                                    Rectangle {
                                        width: 12; height: 12; radius: 6
                                        color: varCard.modelData.color
                                        border.color: Qt.darker(varCard.modelData.color, 1.3)
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: varCard.modelData.title
                                        elide: Text.ElideRight
                                        color: varCard.chosen ? Theme.brand : Theme.ink
                                        font.pixelSize: 13
                                        font.bold: true
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "Цвет: " + varCard.modelData.name.toLowerCase()
                                    elide: Text.ElideRight
                                    color: Theme.muted
                                    font.pixelSize: 11
                                }
                            }

                            TapHandler { onTapped: root.builder.colorIndex = varCard.modelData.index }
                        }
                    }
                }
            }
        }
    }

    // ---------- Модальное окно генерации студийного фото перед добавлением в корзину ----------
    Sheet {
        id: photoSheet
        property bool generating: false
        property string photoUrl: ""
        property string summarySnap: ""
        property string packSnap: ""
        property int totalSnap: 0

        function generateAndAdd() {
            generating = true
            photoUrl = ""
            summarySnap = root.builder.summary()
            packSnap = root.builder.packSummary()
            totalSnap = root.builder.total
            open()
            genTimer.restart()
        }

        function openExisting() {
            generating = false
            photoUrl = root.builder.generatedPhoto
            summarySnap = root.builder.summary()
            packSnap = root.builder.packSummary()
            totalSnap = root.builder.total
            open()
        }

        property Timer genTimer: Timer {
            interval: 340
            repeat: false
            onTriggered: {
                const url = root.builder.generatePhoto()
                root.shop.cart.addBouquet(root.builder)
                photoSheet.photoUrl = url
                photoSheet.generating = false
                nextButton.added = true
            }
        }

        contentItem: Flickable {
            implicitHeight: sheetCol.implicitHeight
            contentHeight: implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: sheetCol
                width: parent.width
                spacing: 12

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: photoSheet.generating ? "Создаём фото вашего букета…" : "Ваш собранный букет"
                color: Theme.ink; font.pixelSize: 19; font.bold: true
            }

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(root.width - 56, 296)
                Layout.preferredHeight: Layout.preferredWidth
                radius: 22
                color: "#f4f2f0"
                border.color: Theme.line

                // Анимация во время генерации фото
                Column {
                    visible: photoSheet.generating
                    anchors.centerIn: parent
                    spacing: 10
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "✨💐✨"
                        font.pixelSize: 36
                        SequentialAnimation on scale {
                            running: photoSheet.generating
                            loops: Animation.Infinite
                            NumberAnimation { from: 0.92; to: 1.08; duration: 420; easing.type: Easing.InOutSine }
                            NumberAnimation { from: 1.08; to: 0.92; duration: 420; easing.type: Easing.InOutSine }
                        }
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Укладываем цветы в упаковку…"
                        color: Theme.muted; font.pixelSize: 13; font.bold: true
                    }
                }

                // Готовое сгенерированное студийное фото букета
                RoundedPhoto {
                    id: finalShot
                    visible: !photoSheet.generating && photoSheet.photoUrl.length > 0
                    anchors.fill: parent
                    radius: 22
                    decodeWidth: 720
                    source: photoSheet.photoUrl
                    opacity: visible ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
                }
            }

            // Появляется сразу ПОСЛЕ генерации фото: подтверждение добавления в корзину
            Rectangle {
                visible: !photoSheet.generating
                Layout.fillWidth: true
                implicitHeight: 38
                radius: 14
                color: Theme.okSoft
                Text {
                    anchors.centerIn: parent
                    text: "✓ Букет добавлен в корзину · " + photoSheet.totalSnap + " BYN"
                    color: Theme.ok; font.pixelSize: 14; font.bold: true
                }
            }

            Column {
                visible: !photoSheet.generating
                Layout.fillWidth: true
                spacing: 3
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: photoSheet.summarySnap
                    color: Theme.ink; font.pixelSize: 14; font.bold: true
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: photoSheet.packSnap
                    color: Theme.muted; font.pixelSize: 12
                }
            }

            PrimaryButton {
                visible: !photoSheet.generating
                Layout.fillWidth: true
                text: "Перейти в корзину"
                onClicked: {
                    photoSheet.close()
                    root.builder.reset()
                    root.openCart()
                }
            }
            PrimaryButton {
                visible: !photoSheet.generating
                Layout.fillWidth: true
                secondary: true
                text: "Остаться в конструкторе"
                onClicked: photoSheet.close()
            }
            }
        }
    }
}
