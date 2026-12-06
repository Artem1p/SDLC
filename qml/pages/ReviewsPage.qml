import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Отзывы о букете: средняя оценка, фильтры, список, свой отзыв со звёздами
SubPage {
    id: root
    required property Shop shop
    required property int productId
    readonly property var p: shop.product(productId)
    property var all: shop.reviews(productId)
    property string filter: "all"   // all, photo, five, low
    readonly property var shown: all.filter(r => filter === "all" || (filter === "photo" && r.photo)
                                              || (filter === "five" && r.stars === 5) || (filter === "low" && r.stars <= 4))
    // распределение оценок по среднему рейтингу букета
    // доли оценок 5…1 по настоящим отзывам
    readonly property var bars: {
        const n = [0, 0, 0, 0, 0]
        for (const r of all)
            n[5 - r.stars]++
        return n.map(c => all.length ? c / all.length : 0)
    }
    readonly property real average: all.length ? all.reduce((s, r) => s + r.stars, 0) / all.length : 0

    title: "Отзывы"
    action: "Написать"
    onActionClicked: write.open()

    Connections { target: root.shop; function onReviewsChanged() { root.all = root.shop.reviews(root.productId) } }
    // при связи с сервером — общие отзывы всех покупателей
    Component.onCompleted: shop.requestReviews(productId)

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

            Card {
                Layout.fillWidth: true
                implicitHeight: 120
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 18
                    Column {
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: root.all.length ? root.average.toFixed(1) : "—"; color: Theme.ink; font.pixelSize: 38; font.bold: true }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "★★★★★"; color: "#e0a43a"; font.pixelSize: 13 }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: root.all.length + " " + Theme.plural(root.all.length, "отзыв", "отзыва", "отзывов"); color: Theme.muted; font.pixelSize: 11 }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Repeater {
                            model: 5
                            delegate: RowLayout {
                                required property int index
                                Layout.fillWidth: true
                                Text { text: 5 - index; color: Theme.muted; font.pixelSize: 10; font.bold: true }
                                Rectangle {
                                    Layout.fillWidth: true
                                    height: 6; radius: 3; color: Theme.soft
                                    Rectangle { width: parent.width * root.bars[index]; height: parent.height; radius: 3; color: "#e0a43a" }
                                }
                            }
                        }
                    }
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: [ { id: "all", t: "Все" }, { id: "photo", t: "📷 С фото" }, { id: "five", t: "5 ★" }, { id: "low", t: "До 4 ★" } ]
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
                delegate: Card {
                    id: review
                    required property var modelData
                    property bool liked: false
                    Layout.fillWidth: true
                    implicitHeight: body.implicitHeight + 28
                    border.color: modelData.mine ? Theme.pink : Theme.line
                    ColumnLayout {
                        id: body
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 8
                        RowLayout {
                            spacing: 10
                            Rectangle {
                                width: 38; height: 38; radius: 19
                                color: ["#f4a6c0", "#9fc2e8", "#b9a4e6", "#9fd1b5"][review.modelData.author.length % 4]
                                Text { anchors.centerIn: parent; text: review.modelData.author[0]; color: "white"; font.pixelSize: 16; font.bold: true }
                            }
                            Column {
                                Layout.fillWidth: true
                                Text { text: review.modelData.author; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                                Text { text: review.modelData.when; color: Theme.muted; font.pixelSize: 11; elide: Text.ElideRight; width: parent.width }
                            }
                            Text { text: "★".repeat(review.modelData.stars) + "☆".repeat(5 - review.modelData.stars); color: "#e0a43a"; font.pixelSize: 13 }
                        }
                        Text { Layout.fillWidth: true; text: review.modelData.text; wrapMode: Text.WordWrap; color: Theme.ink; font.pixelSize: 14; lineHeight: 1.15 }
                        Row {
                            visible: review.modelData.photo
                            spacing: 8
                            Repeater {
                                model: 2
                                Rectangle {
                                    required property int index
                                    width: 64; height: 64; radius: 12; clip: true
                                    color: Theme.soft
                                    BouquetPreview { anchors.centerIn: parent; width: index ? 130 : 64; spec: root.p.preview
                                            photoRadius: index ? 0 : 12
                                            anchors.verticalCenterOffset: index && !photoShown ? 36 : 0 }
                                }
                            }
                        }
                        Rectangle {
                            visible: review.modelData.answer.length > 0
                            Layout.fillWidth: true
                            implicitHeight: answer.implicitHeight + 20
                            radius: 12; color: "#fff4f7"
                            Column {
                                id: answer
                                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                                Text { text: "FlowerBox ответил"; color: Theme.brand; font.pixelSize: 11; font.bold: true }
                                Text { width: parent.width; text: review.modelData.answer; wrapMode: Text.WordWrap; color: Theme.ink; font.pixelSize: 13 }
                            }
                        }
                        Rectangle {
                            visible: !review.modelData.mine
                            width: helpful.implicitWidth + 20; height: 26; radius: 13
                            color: review.liked ? Theme.soft2 : Theme.soft
                            Text { id: helpful; anchors.centerIn: parent; color: Theme.brand; font.pixelSize: 11; font.bold: true
                                   text: "👍 Полезно · " + (review.modelData.helpful + (review.liked ? 1 : 0)) }
                            TapHandler { onTapped: review.liked = !review.liked }
                        }
                    }
                }
            }
            Text {
                visible: root.shown.length === 0
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.all.length === 0 ? (root.shop.api.online ? "Отзывов пока нет — будьте первым" : "Нет связи с магазином — отзывы не загрузились")
                                            : "Таких отзывов пока нет"
                color: Theme.muted; font.pixelSize: 14
            }
        }
    }

    // Свой отзыв
    Sheet {
        id: write
        property int stars: 5
        property bool submitted: false
        readonly property string error: Validator.review(reviewText.text)
        onOpened: { stars = 5; reviewText.text = ""; submitted = false }
        contentItem: ColumnLayout {
            spacing: 12
            Text { text: "Ваш отзыв о «" + root.p.name + "»"; color: Theme.ink; font.pixelSize: 18; font.bold: true; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            Row {
                spacing: 6
                Repeater {
                    model: 5
                    Text {
                        required property int index
                        text: index < write.stars ? "★" : "☆"
                        color: "#e0a43a"; font.pixelSize: 34
                        TapHandler { onTapped: write.stars = index + 1 }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 110
                radius: 14; color: Theme.card
                border.color: reviewText.activeFocus ? Theme.pink : Theme.line; border.width: 1.5
                TextArea {
                    id: reviewText
                    anchors.fill: parent
                    padding: 12
                    wrapMode: TextArea.Wrap
                    placeholderText: "Как вам букет и доставка?"
                    placeholderTextColor: "#c9a9b5"
                    color: Theme.ink; font.pixelSize: 15
                    background: null
                }
            }
            Text { visible: write.submitted && write.error.length > 0; text: "⚠ " + write.error; color: Theme.warn; font.pixelSize: 12; font.bold: true }
            PrimaryButton {
                Layout.fillWidth: true
                text: "Опубликовать"
                onClicked: {
                    write.submitted = true
                    if (write.error.length)
                        return
                    if (!root.shop.addReview(root.productId, write.stars, reviewText.text, UserData.loggedIn ? UserData.name : "")) {
                        root.shop.notify("Нет связи с магазином — отзыв не отправлен")
                        return
                    }
                    root.filter = "all"
                    write.close()
                }
            }
        }
    }
}
