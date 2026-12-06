import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вкладка «Каталог»: поиск, категории, фильтры, сетка букетов (REQ-FUNC-003, REQ-FUNC-004)
Item {
    id: root
    required property Shop shop
    signal openTab(int index)
    readonly property ProductListModel catalog: shop.catalog

    readonly property var categories: [
        { id: "all", name: "Все", e: "🌸" }, { id: "rose", name: "Розы", e: "🌹" }, { id: "peony", name: "Пионы", e: "🌺" },
        { id: "tulip", name: "Тюльпаны", e: "🌷" }, { id: "gerbera", name: "Герберы", e: "🌼" }, { id: "mix", name: "Миксы", e: "💐" },
        { id: "box", name: "В коробке", e: "🎁" }, { id: "basket", name: "В корзине", e: "🧺" }
    ]
    readonly property var sorts: [
        { id: "pop", name: "Популярные" }, { id: "cheap", name: "Сначала дешевле" },
        { id: "exp", name: "Сначала дороже" }, { id: "rate", name: "По рейтингу" }
    ]
    // сколько фильтров из шторки включено — число на кнопке фильтров
    readonly property int activeFilters: (catalog.maxPrice < 200 ? 1 : 0) + (catalog.todayOnly ? 1 : 0)

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.gap
        anchors.rightMargin: Theme.gap
        anchors.topMargin: 12
        spacing: 12

        Text { text: "Каталог"; color: Theme.ink; font.pixelSize: 24; font.bold: true }

        // Поиск и кнопка фильтров
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Rectangle {
                Layout.fillWidth: true
                height: 46; radius: 23
                color: Theme.card
                Image {
                    id: searchIcon
                    anchors { left: parent.left; leftMargin: 16; verticalCenter: parent.verticalCenter }
                    width: 18; height: 18
                    sourceSize: Qt.size(36, 36)
                    source: "qrc:/qt/qml/FlowerBox/resources/icons/search.svg"
                }
                TextField {
                    anchors { left: searchIcon.right; right: parent.right; top: parent.top; bottom: parent.bottom }
                    leftPadding: 10
                    placeholderText: "Найти букет или цветок"
                    placeholderTextColor: Theme.muted
                    color: Theme.ink
                    font.pixelSize: 15
                    background: null
                    onTextChanged: root.catalog.search = text
                }
            }
            Rectangle {
                width: 46; height: 46; radius: 23
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.pinkLight }
                    GradientStop { position: 1; color: Theme.brand }
                }
                Image {
                    anchors.centerIn: parent
                    width: 22; height: 22
                    sourceSize: Qt.size(44, 44)
                    source: "qrc:/qt/qml/FlowerBox/resources/icons/filter.svg"
                }
                Rectangle {
                    visible: root.activeFilters > 0
                    anchors { right: parent.right; top: parent.top; margins: -2 }
                    width: 18; height: 18; radius: 9
                    color: "white"; border.color: Theme.brand; border.width: 1.5
                    Text { anchors.centerIn: parent; text: root.activeFilters; color: Theme.brand; font.pixelSize: 10; font.bold: true }
                }
                TapHandler { onTapped: filters.open() }
            }
        }

        // Категории листаются вбок
        ListView {
            visible: root.shop.productTotal > 0
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            Layout.rightMargin: -Theme.gap
            orientation: ListView.Horizontal
            spacing: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.categories
            delegate: Chip {
                required property var modelData
                text: modelData.e + "  " + modelData.name
                selected: root.catalog.category === modelData.id
                onClicked: root.catalog.category = modelData.id
            }
        }

        RowLayout {
            visible: root.shop.productTotal > 0
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: root.catalog.count + " " + Theme.plural(root.catalog.count, "букет", "букета", "букетов")
                color: Theme.muted; font.pixelSize: 12; font.bold: true
            }
            // сортировка — своя кнопка и своя шторка, отдельно от фильтров
            Rectangle {
                implicitWidth: sortLabel.implicitWidth + 24; implicitHeight: 30; radius: 15
                color: Theme.card; border.color: Theme.line
                Text { id: sortLabel; anchors.centerIn: parent; text: "↕  " + root.sorts.find(s => s.id === root.catalog.sort).name
                       color: Theme.brand; font.pixelSize: 12; font.bold: true }
                TapHandler { onTapped: sortSheet.open() }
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
            boundsBehavior: Flickable.StopAtBounds
            model: root.catalog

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

            // В конце каталога — приглашение в конструктор
            footer: Item {
                width: grid.width
                visible: grid.count > 0
                height: visible ? 96 : 0
                Card {
                    anchors { fill: parent; margins: 6; topMargin: 8; bottomMargin: 18 }
                    border.color: Theme.pink
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        Text { text: "💐"; font.pixelSize: 26 }
                        Column {
                            Layout.fillWidth: true
                            Text { text: "Не нашли свой букет?"; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                            Text { text: "Соберите его сами"; color: Theme.muted; font.pixelSize: 12 }
                        }
                        Text { text: "›"; color: Theme.brand; font.pixelSize: 28 }
                    }
                    TapHandler { onTapped: root.openTab(2) }
                }
            }

            Column {
                visible: root.catalog.count === 0
                anchors.centerIn: parent
                width: parent.width - 40
                spacing: 10
                readonly property bool noBouquets: root.shop.productTotal === 0
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: parent.noBouquets ? "🌷" : "🔍"; font.pixelSize: 40 }
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: parent.noBouquets ? "Букетов пока нет" : "Ничего не нашлось"
                       color: Theme.ink; font.pixelSize: 17; font.bold: true }
                Text { visible: parent.noBouquets; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                       text: "Флорист скоро добавит готовые букеты. Пока можно собрать свой во вкладке «Собери сам»."
                       color: Theme.muted; font.pixelSize: 13 }
                PrimaryButton {
                    visible: !parent.noBouquets
                    anchors.horizontalCenter: parent.horizontalCenter
                    secondary: true
                    implicitWidth: 200
                    text: "Сбросить фильтры"
                    onClicked: { root.catalog.category = "all"; root.catalog.resetFilters() }
                }
            }
        }
    }

    // Шторка фильтров: изменения применяются сразу, кнопка показывает, сколько найдено
    Sheet {
        id: filters
        contentItem: ColumnLayout {
            spacing: 12
            // ползунок и переключатель теряют привязку, когда их двигают, — после «Сбросить» обновляем вручную
            Connections {
                target: root.catalog
                function onFilterChanged() {
                    price.value = root.catalog.maxPrice
                    today.checked = root.catalog.todayOnly
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { Layout.fillWidth: true; text: "Фильтры"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
                Text {
                    text: "Сбросить"; color: Theme.brand; font.pixelSize: 13; font.bold: true
                    TapHandler { onTapped: root.catalog.resetFilters() }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Text { Layout.fillWidth: true; text: "Цена"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
                Text {
                    text: root.catalog.maxPrice >= 200 ? "любая" : "до " + root.catalog.maxPrice + " BYN"
                    color: Theme.brand; font.pixelSize: 13; font.bold: true
                }
            }
            Slider {
                id: price
                Layout.fillWidth: true
                from: 30; to: 200; stepSize: 10
                value: root.catalog.maxPrice
                onMoved: root.catalog.maxPrice = value
                background: Rectangle {
                    x: price.leftPadding; y: price.topPadding + price.availableHeight / 2 - height / 2
                    width: price.availableWidth; height: 6; radius: 3
                    color: Theme.soft2
                    Rectangle { width: price.visualPosition * parent.width; height: parent.height; radius: 3; color: Theme.brand }
                }
                handle: Rectangle {
                    x: price.leftPadding + price.visualPosition * (price.availableWidth - width)
                    y: price.topPadding + price.availableHeight / 2 - height / 2
                    width: 24; height: 24; radius: 12
                    color: "white"; border.color: Theme.brand; border.width: 3
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Column {
                    Layout.fillWidth: true
                    Text { text: "Доставка сегодня"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                    Text { text: "только букеты, которые привезём сегодня"; color: Theme.muted; font.pixelSize: 12 }
                }
                Switch {
                    id: today
                    checked: root.catalog.todayOnly
                    onToggled: root.catalog.todayOnly = checked
                    indicator: Rectangle {
                        implicitWidth: 48; implicitHeight: 28; radius: 14
                        color: today.checked ? Theme.brand : Theme.soft2
                        Rectangle {
                            x: today.checked ? parent.width - width - 3 : 3
                            anchors.verticalCenter: parent.verticalCenter
                            width: 22; height: 22; radius: 11; color: "white"
                            Behavior on x { NumberAnimation { duration: 120 } }
                        }
                    }
                }
            }

            PrimaryButton {
                Layout.fillWidth: true
                Layout.topMargin: 6
                text: "Показать " + root.catalog.count + " " + Theme.plural(root.catalog.count, "букет", "букета", "букетов")
                onClicked: filters.close()
            }
        }
    }

    // Шторка сортировки: выбор сразу применяется и закрывает шторку
    Sheet {
        id: sortSheet
        contentItem: ColumnLayout {
            spacing: 4
            Text { Layout.bottomMargin: 6; text: "Сортировка"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Repeater {
                model: root.sorts
                delegate: Rectangle {
                    id: sortRow
                    required property var modelData
                    readonly property bool chosen: root.catalog.sort === modelData.id
                    Layout.fillWidth: true
                    implicitHeight: 50; radius: 14
                    color: chosen ? Theme.soft : "transparent"
                    Text { anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter }
                           text: sortRow.modelData.name; color: Theme.ink; font.pixelSize: 15; font.bold: sortRow.chosen }
                    Rectangle {
                        anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
                        width: 22; height: 22; radius: 11
                        color: sortRow.chosen ? Theme.brand : "transparent"
                        border.color: sortRow.chosen ? Theme.brand : Theme.soft2; border.width: 2
                        Rectangle { visible: sortRow.chosen; anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: "white" }
                    }
                    TapHandler { onTapped: { root.catalog.sort = sortRow.modelData.id; sortSheet.close() } }
                }
            }
        }
    }
}
