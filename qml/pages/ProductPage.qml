import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Карточка букета: фото, размер S/M/L, состав, дополнения, количество и «В корзину» (REQ-FUNC-003)
Rectangle {
    id: root
    required property Shop shop
    required property int productId
    readonly property var p: shop.product(productId)
    readonly property bool favorite: { shop.favorites.count; return shop.isFavorite(productId) }

    property int sizeIndex: 1
    property var chosenExtras: []
    property int quantity: 1
    property bool added: false
    readonly property int unitPrice: {
        let sum = p.sizes[sizeIndex].price
        for (const e of p.extras)
            if (chosenExtras.indexOf(e.id) >= 0)
                sum += e.price
        return sum
    }

    color: Theme.page

    Flickable {
        id: flick
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: bar.top }
        contentHeight: content.implicitHeight + 20
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: content
            width: parent.width
            spacing: -26   // шторка с описанием наезжает на фото

            // Фото листается: букет, крупный план, в вазе
            Rectangle {
                id: hero
                // у букета с настоящим фото — два кадра: целиком и крупный план
                readonly property string photo: root.p.preview ? (root.p.preview.photo || "") : ""
                width: parent.width
                height: photo ? Math.min(width * 1.05, 440) : 340
                gradient: Gradient {
                    GradientStop { position: 0; color: root.p.bgFrom }
                    GradientStop { position: 1; color: root.p.bgTo }
                }
                clip: true
                SwipeView {
                    id: realPhotos
                    visible: hero.photo.length > 0
                    anchors.fill: parent
                    clip: true
                    // фото «живое»: медленно приближается, при прокрутке страницы уходит вдвое медленнее текста,
                    // а при открытии разворачивается из глубины
                    transform: [
                        Translate { y: Math.max(0, flick.contentY) * 0.45 },
                        Rotation { id: heroTurn; origin.x: hero.width / 2; origin.y: hero.height / 2; axis { x: 0; y: 1; z: 0 } angle: -28 }
                    ]
                    NumberAnimation { target: heroTurn; property: "angle"; to: 0; duration: 620; easing.type: Easing.OutCubic; running: true }
                    RoundedPhoto {
                        source: hero.photo; decodeWidth: 1400
                        SequentialAnimation on zoom {
                            running: realPhotos.visible
                            loops: Animation.Infinite
                            NumberAnimation { from: 1; to: 1.09; duration: 7000; easing.type: Easing.InOutSine }
                            NumberAnimation { from: 1.09; to: 1; duration: 7000; easing.type: Easing.InOutSine }
                        }
                    }
                    RoundedPhoto { source: hero.photo; decodeWidth: 1400; zoom: 1.9 }
                }
                SwipeView {
                    id: photos
                    visible: !hero.photo
                    anchors.fill: parent
                    anchors.topMargin: 30
                    anchors.bottomMargin: 30
                    clip: true
                    Item {
                        BouquetPreview { anchors.centerIn: parent; width: 290; spec: hero.photo ? ({}) : root.p.preview }
                    }
                    Item {
                        clip: true
                        BouquetPreview { anchors.centerIn: parent; anchors.verticalCenterOffset: 150; width: 560; spec: hero.photo ? ({}) : root.p.preview }
                    }
                    Item {
                        // в вазе: тот же букет над стеклянной вазой
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            width: 96; height: 110; radius: 22
                            color: "#66ffffff"; border.color: "#aaffffff"; border.width: 2
                        }
                        BouquetPreview { anchors.horizontalCenter: parent.horizontalCenter; y: -10; width: 240; spec: hero.photo ? ({}) : root.p.preview }
                    }
                }
                Row {
                    readonly property int current: hero.photo ? realPhotos.currentIndex : photos.currentIndex
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 34 }
                    spacing: 5
                    Repeater {
                        model: hero.photo ? 2 : 3
                        Rectangle {
                            required property int index
                            width: index === parent.current ? 18 : 6; height: 6; radius: 3
                            color: index === parent.current ? Theme.brand : "white"
                            Behavior on width { NumberAnimation { duration: 150 } }
                        }
                    }
                }

                // назад и избранное
                Rectangle {
                    x: Theme.gap; y: 14
                    width: 42; height: 42; radius: 21; color: "white"
                    Text { anchors.centerIn: parent; anchors.horizontalCenterOffset: -1; text: "‹"; color: Theme.brand; font.pixelSize: 28; font.bold: true }
                    TapHandler { onTapped: Nav.back() }
                }
                Rectangle {
                    anchors { right: parent.right; rightMargin: Theme.gap }
                    y: 14
                    width: 42; height: 42; radius: 21
                    color: root.favorite ? Theme.brand : "white"
                    Image {
                        anchors.centerIn: parent
                        width: 20; height: 20; sourceSize: Qt.size(40, 40)
                        source: "qrc:/qt/qml/FlowerBox/resources/icons/heart" + (root.favorite ? "_on" : "") + ".svg"
                    }
                    TapHandler { onTapped: root.shop.toggleFavorite(root.productId) }
                }
            }

            // Описание на белой «шторке»
            Rectangle {
                width: parent.width
                implicitHeight: info.implicitHeight + 40
                radius: 28
                color: Theme.page
                ColumnLayout {
                    id: info
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.gap; topMargin: 24 }
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Text { Layout.fillWidth: true; text: root.p.name; color: Theme.ink; font.pixelSize: 24; font.bold: true; wrapMode: Text.WordWrap }
                        Rectangle {
                            visible: root.p.tag.length > 0
                            width: tagText.implicitWidth + 16; height: 24; radius: 10
                            color: root.p.tag === "new" ? "#7b5bc4" : root.p.tag === "sale" ? Theme.ok : Theme.brand
                            Text { id: tagText; anchors.centerIn: parent; color: "white"; font.pixelSize: 11; font.bold: true
                                   text: root.p.tag === "new" ? "NEW" : root.p.tag === "sale" ? "СКИДКА" : "ХИТ" }
                        }
                    }

                    // рейтинг — переход к отзывам
                    Text {
                        text: root.p.reviews > 0
                              ? "<font color='#e0a43a'>★</font> <b>" + root.p.rating.toFixed(1) + "</b> · "
                                + root.p.reviews + " " + Theme.plural(root.p.reviews, "отзыв", "отзыва", "отзывов") + "  ›"
                              : "Пока без отзывов · оставить отзыв  ›"
                        textFormat: Text.StyledText
                        color: Theme.muted; font.pixelSize: 13
                        TapHandler { onTapped: Nav.open("reviews", { productId: root.productId }) }
                    }

                    RowLayout {
                        spacing: 10
                        Text { text: Theme.money(root.p.sizes[root.sizeIndex].price); color: Theme.brand; font.pixelSize: 28; font.bold: true }
                        Text {
                            visible: root.p.oldPrice > 0 && root.sizeIndex === 1
                            text: root.p.oldPrice + " BYN"; color: Theme.muted; font.pixelSize: 14; font.strikeout: true
                        }
                        Rectangle {
                            visible: root.p.oldPrice > 0 && root.sizeIndex === 1
                            width: off.implicitWidth + 14; height: 22; radius: 10; color: Theme.okSoft
                            Text { id: off; anchors.centerIn: parent; color: Theme.ok; font.pixelSize: 12; font.bold: true
                                   text: "−" + Math.round((root.p.oldPrice - root.p.price) * 100 / Math.max(1, root.p.oldPrice)) + "%" }
                        }
                    }

                    Text { Layout.topMargin: 6; text: "Размер букета"; color: Theme.ink; font.pixelSize: 16; font.bold: true }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Repeater {
                            model: root.p.sizes
                            delegate: Card {
                                required property var modelData
                                required property int index
                                Layout.fillWidth: true
                                implicitHeight: 82
                                radius: 18
                                selected: root.sizeIndex === index
                                Column {
                                    anchors.centerIn: parent
                                    spacing: 2
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.id; color: Theme.ink; font.pixelSize: 18; font.bold: true }
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.note; color: Theme.muted; font.pixelSize: 11 }
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.price + " BYN"; color: Theme.brand; font.pixelSize: 13; font.bold: true }
                                }
                                TapHandler { onTapped: root.sizeIndex = index }
                            }
                        }
                    }

                    // у букета только с фото состава по цветам нет — показываем описание флориста
                    Text { Layout.topMargin: 6; text: "Состав"; color: Theme.ink; font.pixelSize: 16; font.bold: true }
                    Text { visible: (root.p.composition || []).length === 0; Layout.fillWidth: true; wrapMode: Text.WordWrap
                           text: root.p.details || ""; color: Theme.ink; font.pixelSize: 14 }
                    Flow {
                        visible: (root.p.composition || []).length > 0
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: root.p.composition
                            delegate: Rectangle {
                                required property string modelData
                                width: compText.implicitWidth + 24; height: 34; radius: 17
                                color: Theme.card; border.color: Theme.line; border.width: 1.5
                                Text { id: compText; anchors.centerIn: parent; text: modelData; color: Theme.ink; font.pixelSize: 13 }
                            }
                        }
                    }

                    Text { Layout.topMargin: 6; text: "Добавить к букету"; color: Theme.ink; font.pixelSize: 16; font.bold: true }
                    Repeater {
                        model: root.p.extras
                        delegate: Card {
                            id: extraCard
                            required property var modelData
                            readonly property bool on: root.chosenExtras.indexOf(modelData.id) >= 0
                            Layout.fillWidth: true
                            implicitHeight: 54
                            radius: 18
                            selected: on
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                Text { text: ({ card: "💌", vase: "🏺", sweets: "🍫" })[extraCard.modelData.id]; font.pixelSize: 20 }
                                Text { Layout.fillWidth: true; text: extraCard.modelData.name; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                                Text { text: "+" + extraCard.modelData.price + " BYN"; color: Theme.brand; font.pixelSize: 13; font.bold: true }
                                Rectangle {
                                    width: 24; height: 24; radius: 8
                                    color: extraCard.on ? Theme.brand : "white"
                                    border.color: extraCard.on ? Theme.brand : Theme.soft2; border.width: 1.5
                                    Text { anchors.centerIn: parent; visible: extraCard.on; text: "✓"; color: "white"; font.pixelSize: 13; font.bold: true }
                                }
                            }
                            TapHandler {
                                onTapped: {
                                    const list = root.chosenExtras.slice()
                                    const i = list.indexOf(extraCard.modelData.id)
                                    if (i >= 0) list.splice(i, 1); else list.push(extraCard.modelData.id)
                                    root.chosenExtras = list
                                }
                            }
                        }
                    }

                    // доставка
                    Card {
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        implicitHeight: 70
                        radius: 18
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 12
                            Text { text: root.p.today ? "⚡" : "🚚"; font.pixelSize: 22 }
                            Column {
                                Layout.fillWidth: true
                                Text { text: root.p.today ? "Привезём сегодня" : "Привезём завтра"; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                                Text { text: "пришлём фото букета перед отправкой"; color: Theme.muted; font.pixelSize: 12 }
                            }
                        }
                    }
                }
            }
        }
    }

    // Количество и «В корзину»
    Rectangle {
        id: bar
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 84
        color: "white"
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        RowLayout {
            anchors.fill: parent
            anchors.margins: Theme.gap
            anchors.topMargin: 14
            anchors.bottomMargin: 18
            spacing: 12
            Stepper {
                value: root.quantity
                minimum: 1; maximum: 20
                onIncrement: { root.quantity++; root.added = false }
                onDecrement: { root.quantity--; root.added = false }
            }
            PrimaryButton {
                Layout.fillWidth: true
                text: root.added ? "В корзине ✓  Перейти" : "В корзину · " + Theme.money(root.unitPrice * root.quantity)
                onClicked: {
                    if (root.added) {
                        Nav.tab(3)
                    } else {
                        root.shop.addConfigured(root.productId, root.sizeIndex, root.chosenExtras, root.quantity)
                        root.added = true
                    }
                }
            }
        }
    }
    onSizeIndexChanged: added = false
    onChosenExtrasChanged: added = false
}
