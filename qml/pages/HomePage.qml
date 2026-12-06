import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Главный экран (REQ-FUNC-002): напоминание о дате, акции, подбор по поводу, хиты продаж
Flickable {
    id: root
    required property Shop shop

    // ближайшая важная дата с включённым напоминанием
    readonly property var nextDate: {
        let best = null, bestDays = 1e9
        const today = new Date()
        for (const d of UserData.dates) {
            if (!d.on)
                continue
            let next = new Date(today.getFullYear(), d.month - 1, d.day)
            if (next < new Date(today.getFullYear(), today.getMonth(), today.getDate()))
                next.setFullYear(today.getFullYear() + 1)
            const days = (next - today) / 86400000
            if (days < bestDays) { best = d; bestDays = days }
        }
        return best
    }
    readonly property var occasions: [
        { id: "bday", e: "🎂", t: "День\nрождения", c: "#ffe3ec" }, { id: "march", e: "💐", t: "8 Марта", c: "#fff0e2" },
        { id: "date", e: "💕", t: "Свидание", c: "#f1e6ff" }, { id: "sorry", e: "🥺", t: "Извинение", c: "#e6f4ea" },
        { id: "wed", e: "💍", t: "Свадьба", c: "#e6f0fb" }
    ]

    contentHeight: column.implicitHeight + 24
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    // круглая кнопка в шапке с точкой-индикатором
    component HeadButton: Rectangle {
        property string icon
        property bool dot: false
        signal clicked()
        width: 42; height: 42; radius: 21
        color: "white"
        Image { anchors.centerIn: parent; width: 20; height: 20; sourceSize: Qt.size(40, 40); source: "qrc:/qt/qml/FlowerBox/resources/icons/" + parent.icon + ".svg" }
        Rectangle { visible: parent.dot; x: 25; y: 9; width: 8; height: 8; radius: 4; color: Theme.pinkLight; border.color: "white"; border.width: 1.5 }
        TapHandler { onTapped: parent.clicked() }
    }

    ColumnLayout {
        id: column
        x: Theme.gap
        width: root.width - 2 * Theme.gap
        spacing: 14

        // Шапка: логотип в левом верхнем углу, уведомления и избранное
        RowLayout {
            Layout.topMargin: 12
            spacing: 6
            Image {
                source: "qrc:/qt/qml/FlowerBox/resources/images/logo.png"
                Layout.preferredWidth: 46; Layout.preferredHeight: 46
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
            Text {
                text: "FlowerBox"
                color: Theme.brand
                font.pixelSize: 26; font.italic: true; font.bold: true
            }
            Item { Layout.fillWidth: true }
            HeadButton { icon: "bell"; dot: !UserData.notificationsRead; onClicked: Nav.open("notifications", {}) }
            HeadButton { icon: "heart"; onClicked: Nav.open("favorites", {}) }
        }

        // Поиск ведёт в каталог
        Rectangle {
            Layout.fillWidth: true
            height: 46; radius: 23
            color: "white"
            Image {
                anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter }
                width: 18; height: 18; sourceSize: Qt.size(36, 36)
                source: "qrc:/qt/qml/FlowerBox/resources/icons/search.svg"
            }
            Text { anchors { left: parent.left; leftMargin: 44; verticalCenter: parent.verticalCenter }
                   text: "Найти букет или цветок"; color: Theme.muted; font.pixelSize: 15 }
            TapHandler { onTapped: Nav.tab(1) }
        }

        // Напоминание о важной дате (REQ-FUNC-011)
        Card {
            visible: root.nextDate !== null
            Layout.fillWidth: true
            implicitHeight: 76
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12
                Rectangle {
                    width: 44; height: 50; radius: 12; color: "white"
                    border.color: Theme.line
                    Column {
                        anchors.fill: parent
                        Rectangle {
                            width: parent.width; height: 16; color: Theme.pink; radius: 12
                            Text { anchors.centerIn: parent; text: root.nextDate ? Theme.monthShort[root.nextDate.month - 1] : ""; color: "white"; font.pixelSize: 10; font.bold: true }
                        }
                        Text { width: parent.width; text: root.nextDate ? root.nextDate.day : ""; horizontalAlignment: Text.AlignHCenter
                               color: Theme.brand; font.pixelSize: 20; font.bold: true }
                    }
                }
                ColumnLayout {
                    // ширина 1 — колонка занимает только остаток строки и не выталкивает кнопку
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Text { text: root.nextDate ? root.nextDate.who + ": " + root.nextDate.what + " 🎂" : ""; color: Theme.ink; font.pixelSize: 14; font.bold: true
                           Layout.fillWidth: true; elide: Text.ElideRight }
                    Text { text: root.nextDate ? Theme.daysUntil(root.nextDate.month, root.nextDate.day) + " — подберём букет?" : ""; color: Theme.ink; font.pixelSize: 13
                           Layout.fillWidth: true; wrapMode: Text.WordWrap }
                }
                Button {
                    text: "Подобрать"
                    onClicked: Nav.open("occasion", { occasion: root.nextDate.what === "8 Марта" ? "march" : root.nextDate.what === "годовщина" ? "date" : "bday" })
                    contentItem: Text { text: parent.text; color: "white"; font.pixelSize: 12; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { radius: 14; color: Theme.brand; implicitWidth: 92; implicitHeight: 30 }
                }
            }
        }

        // Акции листаются; картинка — букет из каталога (если его удалили, берётся первый доступный)
        SwipeView {
            id: banners
            Layout.fillWidth: true
            Layout.preferredHeight: 150
            clip: true
            Repeater {
                // только правдивые акции: скидка из каталога (если флорист её поставил), промокод, бесплатная доставка
                model: {
                    root.shop.catalog.count
                    const list = []
                    const sale = root.shop.promos().find(p => p.oldPrice > 0)
                    if (sale)
                        list.push({ tag: "СКИДКА", t: "−" + Math.round((sale.oldPrice - sale.price) * 100 / sale.oldPrice) + "% на «" + sale.name + "»",
                                    n: sale.price + " BYN вместо " + sale.oldPrice, img: sale.productId, go: "product" })
                    list.push({ tag: "ПРОМОКОД", t: "FLOWER10", n: "−10% на заказ", img: 2, go: "tab" })
                    list.push({ tag: "ДОСТАВКА", t: "Бесплатно от 100 BYN", n: "при заказе от 100 BYN", img: 6, go: "tab" })
                    return list
                }
                delegate: Item {
                    id: banner
                    required property var modelData
                    readonly property var product: { root.shop.catalog.count; return root.shop.productOrFirst(modelData.img) }
                    Rectangle {
                        anchors.fill: parent
                        radius: 24
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: Theme.pink }
                            GradientStop { position: 1; color: "#fbd3e0" }
                        }
                        Column {
                            anchors { left: parent.left; top: parent.top; margins: 18 }
                            width: parent.width * 0.62
                            spacing: 6
                            Rectangle { width: tag.implicitWidth + 16; height: 22; radius: 10; color: "white"
                                Text { id: tag; anchors.centerIn: parent; text: banner.modelData.tag; color: Theme.brand; font.pixelSize: 11; font.bold: true } }
                            Text { width: parent.width; text: banner.modelData.t; color: "white"; font.pixelSize: 22; font.bold: true; wrapMode: Text.WordWrap }
                            Text { text: banner.modelData.n; color: "white"; font.pixelSize: 13 }
                        }
                        BouquetPreview {
                            // фото — аккуратным квадратом справа, рисунок из цветов — у нижнего края
                            anchors { right: parent.right; bottom: parent.bottom; rightMargin: photoShown ? 12 : -6; bottomMargin: photoShown ? 12 : 0 }
                            width: photoShown ? 126 : 150
                            photoRadius: 18
                            spec: banner.product.preview || ({})
                        }
                        TapHandler {
                            onTapped: banner.modelData.go === "tab" || !banner.product.name
                                      ? Nav.tab(1) : Nav.open("product", { productId: banner.product.productId })
                        }
                    }
                }
            }
        }
        Row {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: -6
            spacing: 5
            Repeater {
                model: banners.count
                Rectangle {
                    required property int index
                    width: index === banners.currentIndex ? 18 : 6; height: 6; radius: 3
                    color: index === banners.currentIndex ? Theme.brand : Theme.soft2
                    Behavior on width { NumberAnimation { duration: 150 } }
                }
            }
        }
        Timer { interval: 5000; running: true; repeat: true; onTriggered: banners.currentIndex = (banners.currentIndex + 1) % banners.count }

        // Букетов ещё нет: флорист добавляет их в панели магазина
        Card {
            visible: root.shop.productTotal === 0
            Layout.fillWidth: true
            implicitHeight: emptyCol.implicitHeight + 32
            ColumnLayout {
                id: emptyCol
                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 16 }
                spacing: 4
                Text { Layout.alignment: Qt.AlignHCenter; text: "🌷"; font.pixelSize: 36 }
                Text { Layout.alignment: Qt.AlignHCenter; text: "Букеты скоро появятся"; color: Theme.ink; font.pixelSize: 16; font.bold: true }
                Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: Theme.muted; font.pixelSize: 13
                       text: root.shop.api.online ? "Флорист готовит витрину. А пока можно собрать букет самому."
                                                  : "Нет связи с магазином — проверьте интернет." }
            }
        }

        SectionTitle {
            visible: root.shop.productTotal > 0
            Layout.fillWidth: true; text: "По поводу"; link: "Все"
            TapHandler { onTapped: Nav.open("occasion", { occasion: "bday" }) }
        }
        ListView {
            visible: root.shop.productTotal > 0
            Layout.fillWidth: true
            Layout.preferredHeight: 100
            Layout.rightMargin: -Theme.gap
            orientation: ListView.Horizontal
            spacing: 10
            clip: true
            model: root.occasions
            delegate: Column {
                required property var modelData
                spacing: 6
                width: 70
                Rectangle { width: 60; height: 60; radius: 20; color: parent.modelData.c
                    anchors.horizontalCenter: parent.horizontalCenter
                    Text { anchors.centerIn: parent; text: parent.parent.modelData.e; font.pixelSize: 26 } }
                Text { width: parent.width; text: parent.modelData.t; color: Theme.ink
                       font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap }
                TapHandler { onTapped: Nav.open("occasion", { occasion: parent.modelData.id }) }
            }
        }

        // Хиты продаж: букеты, которые флорист выставил на главную
        SectionTitle {
            visible: root.shop.hits.count > 0
            Layout.fillWidth: true; text: "Хиты продаж"; link: "Все"
            TapHandler { onTapped: { root.shop.catalog.sort = "pop"; Nav.tab(1) } }
        }
        ListView {
            id: hits
            visible: count > 0
            Layout.fillWidth: true
            Layout.preferredHeight: Math.round(160 * 0.86) + 122
            Layout.rightMargin: -Theme.gap
            orientation: ListView.Horizontal
            spacing: 12
            clip: true
            model: root.shop.hits
            delegate: ProductCard {
                width: 160
                height: hits.height
                onFavoriteClicked: root.shop.toggleFavorite(productId)
                onAddClicked: root.shop.addToCart(productId)
            }
        }

        // Переход в конструктор
        Card {
            Layout.fillWidth: true
            implicitHeight: 70
            border.color: Theme.pink
            RowLayout {
                anchors.fill: parent
                anchors.margins: 14
                Text { text: "💐"; font.pixelSize: 28 }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { text: "Собери свой букет"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                    Text { text: "из любых цветов и упаковки"; color: Theme.muted; font.pixelSize: 12 }
                }
                Text { text: "›"; color: Theme.brand; font.pixelSize: 28 }
            }
            TapHandler { onTapped: Nav.tab(2) }
        }
    }
}
