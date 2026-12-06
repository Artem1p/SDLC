import QtQuick
import QtQuick.Layouts
import FlowerBox

// Карточка букета в каталоге и в избранном: нажатие — карточка букета, ♡ — в избранное, «+» — в корзину (REQ-FUNC-003)
Rectangle {
    id: card
    required property int productId
    required property string name
    required property int price
    required property int oldPrice
    required property var preview
    required property string tag
    required property bool today
    required property bool favorite
    required property real rating
    required property int reviews
    required property string bgFrom
    required property string bgTo
    property bool compact: false   // в профиле без рейтинга и метки доставки
    signal favoriteClicked()
    signal addClicked()

    radius: Theme.radius
    color: Theme.card
    implicitHeight: body.implicitHeight + 16

    // появление: карточка поднимается и «откидывается» из глубины; при нажатии слегка вдавливается
    property real appear: 0
    opacity: appear
    scale: tap.pressed ? 0.97 : 1
    Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    transform: [
        Rotation { origin.x: card.width / 2; origin.y: card.height; axis { x: 1; y: 0; z: 0 } angle: -22 * (1 - card.appear) },
        Translate { y: 26 * (1 - card.appear) }
    ]
    SequentialAnimation {
        running: true
        PauseAnimation { duration: (card.productId * 37) % 140 }
        NumberAnimation { target: card; property: "appear"; from: 0; to: 1; duration: 380; easing.type: Easing.OutCubic }
    }

    // нажатие по карточке открывает букет; кнопки ♡ и «+» лежат выше и перехватывают своё нажатие
    MouseArea {
        id: tap
        anchors.fill: parent
        onClicked: Nav.open("product", { productId: card.productId })
    }

    Column {
        id: body
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 7 }
        spacing: 6

        Rectangle {
            id: picture
            width: parent.width
            height: Math.round(width * 0.86)
            radius: 17
            gradient: Gradient {
                GradientStop { position: 0; color: card.bgFrom }
                GradientStop { position: 1; color: card.bgTo }
            }
            // настоящее фото букета занимает всю рамку; без фото — рисунок из цветов
            RoundedPhoto {
                id: photo
                anchors.fill: parent
                radius: parent.radius
                decodeWidth: 600
                source: card.preview.photo || ""
            }
            BouquetPreview {
                visible: !photo.ready
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: parent.height
                spec: photo.ready ? ({}) : card.preview
            }

            // ХИТ / NEW / −N%
            Rectangle {
                visible: card.tag.length > 0
                x: 8; y: 8
                width: tagText.implicitWidth + 14; height: 20; radius: 8
                color: card.tag === "new" ? "#7b5bc4" : card.tag === "sale" ? Theme.ok : Theme.brand
                Text {
                    id: tagText
                    anchors.centerIn: parent
                    color: "white"; font.pixelSize: 10; font.bold: true
                    text: card.tag === "new" ? "NEW"
                        : card.tag === "sale" ? "−" + Math.round((card.oldPrice - card.price) * 100 / card.oldPrice) + "%"
                        : "ХИТ"
                }
            }

            Rectangle {
                id: heart
                anchors { right: parent.right; top: parent.top; margins: 8 }
                width: 28; height: 28; radius: 14
                color: card.favorite ? Theme.brand : "white"
                Behavior on color { ColorAnimation { duration: 150 } }
                // сердечко «подпрыгивает», когда букет добавили в избранное
                SequentialAnimation {
                    id: heartPop
                    NumberAnimation { target: heart; property: "scale"; to: 1.45; duration: 110; easing.type: Easing.OutCubic }
                    NumberAnimation { target: heart; property: "scale"; to: 1; duration: 260; easing.type: Easing.OutBack }
                }
                Connections { target: card; function onFavoriteChanged() { if (card.favorite) heartPop.restart() } }
                Image {
                    anchors.centerIn: parent
                    width: 16; height: 16
                    sourceSize: Qt.size(32, 32)
                    source: "qrc:/qt/qml/FlowerBox/resources/icons/heart" + (card.favorite ? "_on" : "") + ".svg"
                }
                MouseArea { anchors.fill: parent; anchors.margins: -6; onClicked: card.favoriteClicked() }
            }

            Rectangle {
                visible: card.today && !card.compact
                anchors { left: parent.left; bottom: parent.bottom; margins: 8 }
                width: todayText.implicitWidth + 14; height: 20; radius: 10
                color: "#f2ffffff"
                Text { id: todayText; anchors.centerIn: parent; text: "⚡ сегодня"; color: Theme.ok; font.pixelSize: 10; font.bold: true }
            }
        }

        Text {
            width: parent.width
            leftPadding: 4
            text: card.name
            color: Theme.ink; font.pixelSize: 14; font.bold: true
            elide: Text.ElideRight
        }
        Text {
            visible: !card.compact
            leftPadding: 4
            text: card.reviews > 0 ? "<font color='#e0a43a'>★</font> " + card.rating.toFixed(1) + " · " + card.reviews + " "
                                     + Theme.plural(card.reviews, "отзыв", "отзыва", "отзывов")
                                   : "пока без отзывов"
            textFormat: Text.StyledText
            color: Theme.muted; font.pixelSize: 11
        }
        RowLayout {
            width: parent.width
            Text {
                Layout.leftMargin: 4
                Layout.alignment: Qt.AlignBaseline
                text: card.price + " BYN"; color: Theme.brand; font.pixelSize: 16; font.bold: true
            }
            Text {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignBaseline
                visible: card.oldPrice > 0
                text: card.oldPrice; color: Theme.muted; font.pixelSize: 11; font.strikeout: true
            }
            Item { Layout.fillWidth: true; visible: card.oldPrice === 0 }
            Rectangle {
                id: plus
                width: 30; height: 30; radius: 10
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: Theme.pinkLight }
                    GradientStop { position: 1; color: Theme.brand }
                }
                Text { anchors.centerIn: parent; text: "+"; color: "white"; font.pixelSize: 20; font.bold: true }
                // короткий «прыжок» кнопки — товар ушёл в корзину
                SequentialAnimation {
                    id: bump
                    NumberAnimation { target: plus; property: "scale"; to: 1.25; duration: 90 }
                    NumberAnimation { target: plus; property: "scale"; to: 1; duration: 140 }
                }
                MouseArea {
                    anchors.fill: parent; anchors.margins: -6
                    onClicked: {
                        bump.restart()
                        // фото букета летит из карточки в корзину
                        const from = picture.mapToItem(null, picture.width / 2, picture.height / 2)
                        Nav.fly(from.x, from.y, card.preview.photo || "")
                        card.addClicked()
                    }
                }
            }
        }
    }
}
