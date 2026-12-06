import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Избранное (♡ на главной): сетка букетов, «сообщить, если подешевеет», всё сразу в корзину
SubPage {
    id: root
    required property Shop shop

    title: "Избранное"
    action: shop.favorites.count + " " + Theme.plural(shop.favorites.count, "букет", "букета", "букетов")

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.gap
        anchors.rightMargin: Theme.gap
        spacing: 12

        Card {
            Layout.fillWidth: true
            implicitHeight: 50
            radius: 18
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                Text { Layout.fillWidth: true; text: "🔔  Сообщить, если подешевеет"; color: Theme.ink; font.pixelSize: 13; font.bold: true }
                Toggle { checked: UserData.notify.price; onToggled: UserData.setNotify("price", checked) }
            }
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: -6
            Layout.rightMargin: -6
            clip: true
            cellWidth: width / 2
            cellHeight: Math.round(cellWidth * 0.86) + 108
            model: root.shop.favorites
            delegate: Item {
                width: grid.cellWidth
                height: grid.cellHeight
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
                ProductCard {
                    anchors.fill: parent
                    anchors.margins: 6
                    productId: parent.productId; name: parent.name; price: parent.price; oldPrice: parent.oldPrice
                    preview: parent.preview; tag: parent.tag; today: parent.today; favorite: parent.favorite
                    rating: parent.rating; reviews: parent.reviews; bgFrom: parent.bgFrom; bgTo: parent.bgTo
                    onFavoriteClicked: root.shop.toggleFavorite(productId)
                    onAddClicked: root.shop.addToCart(productId)
                }
            }
            Column {
                visible: grid.count === 0
                anchors.centerIn: parent
                spacing: 8
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "♡"; color: Theme.pink; font.pixelSize: 48 }
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Пока пусто"; color: Theme.ink; font.pixelSize: 17; font.bold: true }
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "нажми ♡ на букете в каталоге"; color: Theme.muted; font.pixelSize: 13 }
            }
        }

        PrimaryButton {
            visible: grid.count > 0
            Layout.fillWidth: true
            Layout.bottomMargin: 16
            property bool done: false
            text: done ? "В корзине ✓  Перейти" : "Всё в корзину · " + Theme.money(root.shop.favoritesTotal)
            onClicked: {
                if (done) {
                    Nav.tab(3)
                } else {
                    root.shop.addFavoritesToCart()
                    done = true
                }
            }
        }
    }
}
