import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import FlowerBoxServer

// Панель флориста: заказы и их статусы, чаты с клиентами, отзывы, цены, настройки сервера
ApplicationWindow {
    id: window
    width: 1120
    height: 760
    visible: true
    title: "FlowerBox — сервер и панель флориста"
    color: page
    font.family: "Segoe UI"

    readonly property color page: "#fff7f9"
    readonly property color soft: "#ffe6ee"
    readonly property color soft2: "#ffd0dd"
    readonly property color pink: "#f4a6c0"
    readonly property color brand: "#b8406f"
    readonly property color ink: "#5b3445"
    readonly property color muted: "#a8798a"
    readonly property color line: "#f6dbe4"
    readonly property color ok: "#3f8a5f"
    readonly property color okSoft: "#e9f6ee"
    readonly property var statusNames: ["Принят", "Собран", "В пути", "Вручён"]
    property alias tab: tabs.currentIndex

    ShopServer { id: server }

    function time(ms) { return new Date(ms).toLocaleString(Qt.locale("ru_RU"), "d MMM, hh:mm") }
    function openForm(name) {
        if (name === "flower")
            newFlower.openForm()
        else
            newProduct.openForm()
    }

    // ---------- общие элементы ----------
    component Box: Rectangle {
        radius: 18; color: "white"; border.color: window.line; border.width: 2
    }
    component Pill: Rectangle {
        property alias text: label.text
        property bool good: false
        implicitWidth: label.implicitWidth + 18; implicitHeight: 24; radius: 12
        color: good ? window.okSoft : window.soft
        Text { id: label; anchors.centerIn: parent; color: parent.good ? window.ok : window.brand; font.pixelSize: 12; font.bold: true }
    }
    component PinkButton: Button {
        id: b
        property bool on: true
        font.pixelSize: 13; font.bold: true
        contentItem: Text { text: b.text; font: b.font; color: b.on ? "white" : window.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle { implicitHeight: 34; implicitWidth: 90; radius: 12; color: b.on ? window.brand : "white"; border.color: b.on ? window.brand : window.line; border.width: 2
                                opacity: b.enabled ? (b.down ? 0.8 : 1) : 0.5 }
    }
    // галочка в стиле панели (корректная ширина и с текстом, и без текста, центрируется в широких ячейках таблицы)
    component Check: CheckBox {
        id: cb
        padding: 0
        spacing: 10
        readonly property string labelText: cb.text.trim()
        implicitWidth: labelText.length > 0 ? 24 + spacing + checkLabel.implicitWidth : 24
        implicitHeight: Math.max(24, checkLabel.implicitHeight)
        indicator: Rectangle {
            width: 24; height: 24; radius: 7
            x: cb.leftPadding + (cb.labelText.length === 0 ? Math.max(0, (cb.width - 24) / 2) : 0)
            y: (cb.height - 24) / 2
            color: cb.checked ? window.brand : "white"
            border.color: cb.checked ? window.brand : window.soft2; border.width: 2
            Text { anchors.centerIn: parent; visible: cb.checked; text: "✓"; color: "white"; font.pixelSize: 14; font.bold: true }
        }
        contentItem: Item {
            visible: cb.labelText.length > 0
            implicitWidth: cb.labelText.length > 0 ? 24 + cb.spacing + checkLabel.implicitWidth : 0
            implicitHeight: checkLabel.implicitHeight
            Text {
                id: checkLabel
                x: 24 + cb.spacing
                height: parent.height
                text: cb.labelText
                color: window.ink
                font.pixelSize: 14
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
    // окно поверх панели: белое, со скруглением — независимо от темы Windows
    component PanelDialog: Dialog {
        id: dlg
        anchors.centerIn: Overlay.overlay
        modal: true
        padding: 22
        topPadding: 6
        background: Rectangle { radius: 22; color: "white"; border.color: window.line; border.width: 2 }
        header: Text { text: dlg.title; color: window.ink; font.pixelSize: 20; font.bold: true; padding: 22; bottomPadding: 8 }
        footer: DialogButtonBox {
            visible: count > 0
            background: null
            padding: 16
            delegate: PinkButton { }
        }
        Overlay.modal: Rectangle { color: "#665b3445" }
    }
    component Input: TextField {
        color: window.ink; font.pixelSize: 14
        placeholderTextColor: "#c9a9b5"
        leftPadding: 12
        background: Rectangle { implicitHeight: 36; radius: 12; color: "white"; border.color: parent.activeFocus ? window.pink : window.line; border.width: 2 }
    }

    header: Rectangle {
        height: 64; color: "white"
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: window.line }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22; anchors.rightMargin: 22
            spacing: 18
            Text { text: "FlowerBox"; color: window.brand; font.pixelSize: 26; font.italic: true; font.bold: true }
            TabBar {
                id: tabs
                background: null
                spacing: 6
                Repeater {
                    model: [ "Заказы", "Чаты", "Отзывы", "Каталог", "Конструктор", "Клиенты", "Сервер" ]
                    TabButton {
                        id: tb
                        required property string modelData
                        required property int index
                        // сколько заказов в работе (вручённые и отменённые не считаются)
                        readonly property int badge: index === 0 ? server.orders.filter(o => o.status < 3).length : index === 1 ? server.unread : 0
                        width: implicitWidth + 10
                        contentItem: Text { text: tb.modelData + (tb.badge ? "  " + tb.badge : ""); color: tb.checked ? "white" : window.brand
                                            font.pixelSize: 14; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { implicitHeight: 36; radius: 16; color: tb.checked ? window.brand : window.soft }
                    }
                }
            }
            Item { Layout.fillWidth: true }
            Rectangle { width: 10; height: 10; radius: 5; color: server.running ? window.ok : "#d0485b" }
            Text { text: server.running ? "сервер работает" : "сервер не запущен"; color: window.muted; font.pixelSize: 13 }
        }
    }

    StackLayout {
        anchors.fill: parent
        anchors.margins: 20
        currentIndex: tabs.currentIndex

        // ---------- заказы ----------
        ListView {
            clip: true
            spacing: 12
            model: server.orders
            Text { visible: parent.count === 0; anchors.centerIn: parent; text: "Заказов пока нет — оформите заказ в приложении"; color: window.muted; font.pixelSize: 16 }
            delegate: Box {
                id: order
                required property var modelData
                width: ListView.view.width
                height: orderBody.implicitHeight + 28
                ColumnLayout {
                    id: orderBody
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    spacing: 6
                    RowLayout {
                        spacing: 10
                        Text { text: "№ " + order.modelData.number; color: window.ink; font.pixelSize: 17; font.bold: true }
                        Pill { text: order.modelData.statusName + (order.modelData.status === 2 ? " · " + order.modelData.minutesLeft + " мин" : ""); good: order.modelData.status === 3
                               opacity: order.modelData.status === 4 ? 0.6 : 1 }
                        // покупатель может отменить заказ сам — пока он «Принят»
                        Text { text: window.time(order.modelData.created); color: window.muted; font.pixelSize: 13 }
                        Item { Layout.fillWidth: true }
                        Text { text: order.modelData.total + " BYN"; color: window.brand; font.pixelSize: 17; font.bold: true }
                    }
                    Repeater {
                        model: order.modelData.items
                        Text { required property var modelData; text: "• " + modelData.title + " × " + modelData.quantity + "  —  " + String(modelData.details).replace(/\n/g, ", ")
                               color: window.ink; font.pixelSize: 13 }
                    }
                    Text {
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        text: "Кому: <b>" + (order.modelData.recipient || "—") + (order.modelData.recipientPhone ? ", " + order.modelData.recipientPhone : "")
                              + "</b>   Адрес: <b>" + (order.modelData.address || "—")
                              + "</b>   Когда: <b>" + order.modelData.slot + "</b>   Оплата: " + (order.modelData.payment || "—")
                              + (order.modelData.phone ? "   Клиент: " + order.modelData.phone : "")
                        textFormat: Text.StyledText; color: window.muted; font.pixelSize: 13
                    }
                    Text { visible: order.modelData.note.length > 0; text: "Открытка: «" + order.modelData.note + "»"; color: window.muted; font.pixelSize: 13 }
                    RowLayout {
                        Layout.topMargin: 4
                        spacing: 8
                        Repeater {
                            model: window.statusNames
                            PinkButton {
                                required property string modelData
                                required property int index
                                text: modelData
                                on: order.modelData.status === index
                                enabled: order.modelData.status !== 4
                                onClicked: server.setStatus(order.modelData.number, index)
                            }
                        }
                        Item { Layout.fillWidth: true }
                        // отменённый заказ можно вернуть в работу кнопкой «Принят»
                        PinkButton {
                            on: false
                            text: order.modelData.status === 4 ? "Вернуть в работу" : "Отменить заказ"
                            visible: order.modelData.status !== 3
                            onClicked: order.modelData.status === 4 ? server.setStatus(order.modelData.number, 0) : confirmCancel.ask(order.modelData.number)
                        }
                    }
                }
            }
        }

        // ---------- чаты ----------
        RowLayout {
            id: chatsTab
            property string current: server.chats.length ? (server.chats.some(c => c.client === chosen) ? chosen : server.chats[0].client) : ""
            property string chosen: ""
            readonly property var chat: server.chats.find(c => c.client === current) || null
            spacing: 14
            function syncRead() {
                if (tabs.currentIndex === 1 && chat && chat.unread)
                    server.markRead(chat.client)
            }
            onChatChanged: syncRead()
            Connections {
                target: tabs
                function onCurrentIndexChanged() { chatsTab.syncRead() }
            }
            Component.onCompleted: Qt.callLater(syncRead)

            ListView {
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                clip: true
                spacing: 8
                model: server.chats
                delegate: Box {
                    required property var modelData
                    width: ListView.view.width; height: 64
                    border.color: modelData.client === chatsTab.current ? window.brand : window.line
                    Column {
                        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 12 }
                        Text { width: parent.width; elide: Text.ElideRight; text: modelData.name + (modelData.unread ? "   ● " + modelData.unread : ""); color: window.ink; font.pixelSize: 14; font.bold: true }
                        Text { width: parent.width; elide: Text.ElideRight; color: window.muted; font.pixelSize: 12
                               text: modelData.messages.length ? modelData.messages[modelData.messages.length - 1].text : "" }
                    }
                    TapHandler { onTapped: { chatsTab.chosen = modelData.client; server.markRead(modelData.client) } }
                }
                Text { visible: parent.count === 0; anchors.centerIn: parent; text: "Клиенты ещё не писали"; color: window.muted; font.pixelSize: 14 }
            }
            Box {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Text {
                    visible: chatsTab.chat === null
                    anchors.centerIn: parent
                    text: "Здесь появится переписка с покупателями"
                    color: window.muted
                    font.pixelSize: 15
                }
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    ListView {
                        id: messages
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        model: chatsTab.chat ? chatsTab.chat.messages : []
                        onCountChanged: positionViewAtEnd()
                        delegate: Item {
                            required property var modelData
                            width: messages.width
                            height: bubble.height
                            Rectangle {
                                id: bubble
                                readonly property bool mine: modelData.from === "florist"
                                x: mine ? parent.width - width : 0
                                width: Math.min(Math.max(msgText.implicitWidth, msgTime.implicitWidth + 8) + 28, messages.width * 0.7)
                                height: msgText.implicitHeight + msgTime.implicitHeight + 24
                                radius: 14
                                color: mine ? window.brand : window.soft
                                Text { id: msgText; x: 14; y: 8; width: parent.width - 28; text: modelData.text; wrapMode: Text.WordWrap; color: bubble.mine ? "white" : window.ink; font.pixelSize: 14 }
                                Text { id: msgTime; anchors { right: parent.right; bottom: parent.bottom; margins: 6; rightMargin: 12 }
                                       text: window.time(modelData.time); color: bubble.mine ? "#ddffffff" : window.muted; font.pixelSize: 10 }
                            }
                        }
                    }
                    RowLayout {
                        enabled: chatsTab.chat !== null
                        Input { id: replyField; Layout.fillWidth: true; placeholderText: "Ответ клиенту…"; onAccepted: send.clicked() }
                        PinkButton {
                            id: send
                            text: "Отправить"
                            enabled: replyField.text.trim().length > 0
                            onClicked: { server.reply(chatsTab.current, replyField.text); replyField.text = "" }
                        }
                    }
                }
            }
        }

        // ---------- отзывы ----------
        ListView {
            clip: true
            spacing: 10
            model: server.reviews
            Text { visible: parent.count === 0; anchors.centerIn: parent; text: "Отзывов пока нет — покупатели могут оставить отзыв в карточке букета"; color: window.muted; font.pixelSize: 16 }
            delegate: Box {
                id: review
                required property var modelData
                width: ListView.view.width
                height: reviewBody.implicitHeight + 28
                ColumnLayout {
                    id: reviewBody
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                    spacing: 6
                    RowLayout {
                        spacing: 10
                        Text { text: review.modelData.author; color: window.ink; font.pixelSize: 15; font.bold: true }
                        Text { text: "★".repeat(review.modelData.stars) + "☆".repeat(5 - review.modelData.stars); color: "#e0a43a"; font.pixelSize: 14 }
                        Text { text: "«" + review.modelData.productName + "» · " + window.time(review.modelData.time); color: window.muted; font.pixelSize: 13 }
                        Item { Layout.fillWidth: true }
                        PinkButton { text: "Удалить"; on: false; onClicked: server.deleteReview(review.modelData.product, review.modelData.id) }
                    }
                    Text { Layout.fillWidth: true; text: review.modelData.text; wrapMode: Text.WordWrap; color: window.ink; font.pixelSize: 14 }
                    RowLayout {
                        Input { id: answer; Layout.fillWidth: true; text: review.modelData.answer; placeholderText: "Ответ магазина" }
                        PinkButton { text: "Ответить"; onClicked: server.answerReview(review.modelData.product, review.modelData.id, answer.text) }
                    }
                }
            }
        }

        // ---------- каталог ----------
        ListView {
            clip: true
            spacing: 8
            model: server.products
            header: ColumnLayout {
                width: ListView.view.width
                spacing: 10
                PinkButton { text: "＋ Добавить букет"; Layout.preferredWidth: 200; onClicked: newProduct.openForm() }
                Text { visible: server.products.length === 0; Layout.topMargin: 6; color: window.muted; font.pixelSize: 15
                       text: "Букетов пока нет — добавьте первый: фото, название, описание и цена. Он появится в каталоге и на главной." }
                RowLayout {
                    visible: server.products.length > 0
                    Layout.fillWidth: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 12
                    Layout.bottomMargin: 4
                    spacing: 10
                    Item { Layout.preferredWidth: 50 }
                    Text { Layout.fillWidth: true; Layout.minimumWidth: 160; text: "Букет"; color: window.muted; font.bold: true }
                    Text { Layout.preferredWidth: 96; text: "Цена, BYN"; color: window.muted; font.bold: true }
                    Text { Layout.preferredWidth: 104; text: "Старая цена"; color: window.muted; font.bold: true }
                    Text { Layout.preferredWidth: 76; text: "Сегодня"; color: window.muted; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Text { Layout.preferredWidth: 92; text: "На главной"; color: window.muted; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Item { Layout.preferredWidth: 318 }
                }
            }
            delegate: Box {
                id: product
                required property var modelData
                width: ListView.view.width
                height: Math.max(74, prodRow.implicitHeight + 24)
                // удалённый букет показан бледным: в приложении его нет, но его можно вернуть
                opacity: modelData.hidden ? 0.5 : 1
                RowLayout {
                    id: prodRow
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10
                    Rectangle {
                        Layout.preferredWidth: 50; Layout.preferredHeight: 50; radius: 10; color: window.soft; clip: true
                        BouquetPreview { anchors.fill: parent; photoRadius: 10; spec: product.modelData.preview }
                        // нажатие на картинку — выбрать или заменить настоящее фото букета
                        TapHandler { onTapped: bouquetPhotoPicker.pick(product.modelData.id) }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                    }
                    Column {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 160
                        spacing: 2
                        Text { width: parent.width; elide: Text.ElideRight
                               text: product.modelData.name + (product.modelData.hidden ? "  · удалён" : "") + (product.modelData.photo ? "" : "  · без фото — нажмите на картинку")
                               color: window.ink; font.pixelSize: 15; font.bold: true }
                        Text { width: parent.width; elide: Text.ElideRight
                               readonly property string err: Validator.price(price.text, 1, 99999)
                                                             || (oldPrice.text.trim().length && oldPrice.text.trim() !== "0"
                                                                 && Validator.price(oldPrice.text, parseInt(price.text) + 1, 99999) ? "Старая цена должна быть больше новой" : "")
                               text: err || product.modelData.details; color: err ? "#d0485b" : window.muted; font.pixelSize: 12 }
                    }
                    Input { id: price; Layout.preferredWidth: 96; text: product.modelData.price; maximumLength: 5 }
                    Input { id: oldPrice; Layout.preferredWidth: 104; text: product.modelData.oldPrice > 0 ? product.modelData.oldPrice : ""; placeholderText: "—"; maximumLength: 5 }
                    Check { id: today; Layout.preferredWidth: 76; checked: product.modelData.today }
                    Check { Layout.preferredWidth: 92; checked: product.modelData.home; onToggled: server.setProductHome(product.modelData.id, checked) }
                    PinkButton {
                        Layout.preferredWidth: 106; text: "Сохранить"
                        enabled: !Validator.price(price.text, 1, 99999).length
                                 && (!oldPrice.text.trim().length || oldPrice.text.trim() === "0" || !Validator.price(oldPrice.text, parseInt(price.text) + 1, 99999).length)
                        onClicked: server.updateProduct(product.modelData.id, parseInt(price.text), parseInt(oldPrice.text) || 0, today.checked)
                    }
                    PinkButton {
                        Layout.preferredWidth: 96
                        on: false
                        text: product.modelData.hidden ? "Стереть" : "Изменить"
                        onClicked: product.modelData.hidden ? confirmErase.ask(product.modelData) : newProduct.openEdit(product.modelData)
                    }
                    PinkButton {
                        Layout.preferredWidth: 96
                        on: false
                        text: product.modelData.hidden ? "Вернуть" : "Удалить"
                        onClicked: product.modelData.hidden ? server.setProductHidden(product.modelData.id, false) : confirmDelete.ask(product.modelData)
                    }
                }
            }
            PanelDialog {
                id: confirmDelete
                property var item: ({})
                function ask(p) { item = p; open() }
                anchors.centerIn: Overlay.overlay
                modal: true
                title: "Удалить букет «" + (item.name || "") + "»?"
                standardButtons: Dialog.Yes | Dialog.No
                Text { text: "Он пропадёт из каталога и с главной в приложении.\nВернуть можно кнопкой «Вернуть»."; color: window.ink; font.pixelSize: 14 }
                onAccepted: server.setProductHidden(item.id, true)
            }
            PanelDialog {
                id: confirmErase
                property var item: ({})
                function ask(p) { item = p; open() }
                title: "Стереть букет «" + (item.name || "") + "» насовсем?"
                standardButtons: Dialog.Yes | Dialog.No
                Text { text: "Букет, его фото и отзывы будут стёрты.\nВернуть его уже не получится."; color: window.ink; font.pixelSize: 14 }
                onAccepted: { const e = server.deleteProduct(item.id); if (e.length) info.show(e) }
            }
        }

        // ---------- конструктор: цветы, цены, упаковки, цвета ----------
        ScrollView {
            id: builderScroll
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: builderScroll.availableWidth
                spacing: 14
                Text { text: "Цветы в «Собери сам»"; color: window.ink; font.pixelSize: 18; font.bold: true }
                Text { color: window.muted; font.pixelSize: 13; text: "Снимите галочку — цветок пропадёт из конструктора у всех покупателей. Цена — за стебель." }
                PinkButton { text: "＋ Добавить цветок"; Layout.preferredWidth: 200; onClicked: newFlower.openForm() }
                Text { visible: server.builder.flowers.length === 0; color: window.ink; font.pixelSize: 15
                       text: "Цветов пока нет. Добавьте первый — он сразу появится в «Собери сам» у покупателей." }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 10; rowSpacing: 10
                    Repeater {
                        model: server.builder.flowers
                        delegate: Box {
                            id: flower
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            height: 76
                            opacity: modelData.enabled ? 1 : 0.55
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                Rectangle {
                                    Layout.preferredWidth: 60; Layout.preferredHeight: 60; radius: 10; color: window.page; clip: true
                                    Image { anchors.fill: parent; fillMode: Image.PreserveAspectCrop; mipmap: true
                                            source: server.flowerThumb(flower.modelData.id) }
                                }
                                Check { checked: flower.modelData.enabled; onToggled: server.setFlowerEnabled(flower.modelData.id, checked) }
                                Column {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 140
                                    Text { width: parent.width; text: flower.modelData.name; color: window.ink; font.pixelSize: 15; font.bold: true; elide: Text.ElideRight }
                                    Text { visible: text.length > 0; color: "#d0485b"; font.pixelSize: 11; text: fprice.error }
                                }
                                Input {
                                    id: fprice
                                    readonly property string error: Validator.price(text, 1, 999)
                                    Layout.preferredWidth: 70; text: flower.modelData.price; maximumLength: 3
                                }
                                Text { text: "BYN"; color: window.muted }
                                PinkButton { Layout.preferredWidth: 46; text: "✓"; enabled: !fprice.error.length; onClicked: server.setFlowerPrice(flower.modelData.id, parseInt(fprice.text)) }
                                PinkButton {
                                    visible: flower.modelData.custom
                                    Layout.preferredWidth: 46; on: false; text: "✕"
                                    onClicked: { const e = server.deleteFlower(flower.modelData.id); if (e.length) info.show(e) }
                                }
                            }
                        }
                    }
                }

                Text { Layout.topMargin: 6; text: "Упаковка"; color: window.ink; font.pixelSize: 18; font.bold: true }
                RowLayout {
                    spacing: 12
                    Repeater {
                        model: [ { id: "paper", t: "📜 Бумага" }, { id: "basket", t: "🧺 Корзина" }, { id: "box", t: "🎁 Коробка" } ]
                        delegate: Box {
                            required property var modelData
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: 54
                            implicitWidth: 200
                            implicitHeight: 54
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10
                                Check { checked: server.builder.packs[modelData.id]; onToggled: server.setPackEnabled(modelData.id, checked) }
                                Text { Layout.fillWidth: true; text: modelData.t; color: window.ink; font.pixelSize: 15; font.bold: true }
                            }
                        }
                    }
                }

                Text { Layout.topMargin: 6; text: "Цвета упаковки"; color: window.ink; font.pixelSize: 18; font.bold: true }
                Text { color: window.muted; font.pixelSize: 13; text: "Нажмите на цвет, чтобы убрать его или вернуть" }
                Flow {
                    Layout.fillWidth: true
                    spacing: 12
                    Repeater {
                        model: ["Пудровый", "Розовый", "Белый", "Крафт", "Лавандовый", "Мятный", "Голубой", "Графит"]
                        delegate: Column {
                            required property string modelData
                            required property int index
                            readonly property bool on: server.builder.colors[index]
                            spacing: 4
                            opacity: on ? 1 : 0.45
                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: 48; height: 48; radius: 24
                                color: ["#f6c1d1", "#ee8fb3", "#f7f2ef", "#d7b291", "#c9b5e6", "#b5dfcb", "#b9d4f0", "#4a3f44"][index]
                                border.color: parent.on ? window.brand : window.line; border.width: parent.on ? 3 : 1
                                Text { anchors.centerIn: parent; visible: !parent.parent.on; text: "✕"; color: index === 7 ? "white" : window.ink; font.pixelSize: 18; font.bold: true }
                                TapHandler { onTapped: server.setColorEnabled(index, !parent.parent.on) }
                            }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; color: window.ink; font.pixelSize: 12 }
                        }
                    }
                }
            }
        }

        // ---------- клиенты ----------
        ListView {
            clip: true
            spacing: 8
            model: server.users
            Text { visible: parent.count === 0; anchors.centerIn: parent; text: "Пока никто не зарегистрировался"; color: window.muted; font.pixelSize: 16 }
            delegate: Box {
                required property var modelData
                width: ListView.view.width
                height: 58
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 14
                    Text { text: modelData.name || "без имени"; color: window.ink; font.pixelSize: 15; font.bold: true; Layout.preferredWidth: 200 }
                    Text { text: modelData.phone; color: window.ink; font.pixelSize: 14; Layout.preferredWidth: 160 }
                    Pill { text: modelData.password ? "пароль" : "по коду"; good: modelData.password }
                    Pill { visible: modelData.telegram; text: "Telegram"; good: true }
                    Item { Layout.fillWidth: true }
                    Text { text: modelData.orders + " " + (modelData.orders === 1 ? "заказ" : modelData.orders >= 2 && modelData.orders <= 4 ? "заказа" : "заказов"); color: window.muted; font.pixelSize: 13 }
                }
            }
        }

        // ---------- настройки сервера ----------
        ScrollView {
            id: serverScroll
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: serverScroll.availableWidth
                spacing: 14
                // магазин: что видит покупатель и когда возможна доставка
                Box {
                    id: shopBox
                    property string error: ""
                    property bool saved: false
                    Layout.fillWidth: true
                    implicitHeight: shopForm.implicitHeight + 28
                    ColumnLayout {
                        id: shopForm
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 10
                        Text { text: "Магазин"; color: window.ink; font.pixelSize: 17; font.bold: true }
                        Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.muted; font.pixelSize: 13
                               text: "Телефон и адрес покупатель видит в приложении. По часам доставки строятся двухчасовые интервалы при оформлении заказа: "
                                     + "сегодня предлагаются только те, к которым букет успеют собрать." }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 4
                            columnSpacing: 14; rowSpacing: 10
                            Text { text: "Название"; color: window.muted; font.bold: true }
                            Input { id: shopName; Layout.fillWidth: true; maximumLength: 30; text: server.shop.name; onTextEdited: shopBox.saved = false }
                            Text { text: "Телефон"; color: window.muted; font.bold: true }
                            Input { id: shopPhone; Layout.fillWidth: true; maximumLength: 20; text: server.shop.phone; placeholderText: "+375 29 123-45-67"; onTextEdited: shopBox.saved = false }
                            Text { text: "Адрес"; color: window.muted; font.bold: true }
                            Input { id: shopAddress; Layout.columnSpan: 3; Layout.fillWidth: true; maximumLength: 100; text: server.shop.address
                                    placeholderText: "Город, улица, дом — необязательно"; onTextEdited: shopBox.saved = false }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 14
                            Text { text: "Доставка с"; color: window.muted; font.bold: true }
                            Input { id: shopOpen; Layout.preferredWidth: 64; maximumLength: 2; text: server.shop.openHour; onTextEdited: shopBox.saved = false }
                            Text { text: "до"; color: window.muted }
                            Input { id: shopClose; Layout.preferredWidth: 64; maximumLength: 2; text: server.shop.closeHour; onTextEdited: shopBox.saved = false }
                            Text { text: "часов"; color: window.muted }
                            Item { Layout.preferredWidth: 16 }
                            Text { text: "Курьер в пути, мин"; color: window.muted; font.bold: true }
                            Input { id: shopDelivery; Layout.preferredWidth: 76; maximumLength: 3; text: server.shop.deliveryMinutes; onTextEdited: shopBox.saved = false }
                            Item { Layout.preferredWidth: 16 }
                            Text { text: "На сборку букета, мин"; color: window.muted; font.bold: true }
                            Input { id: shopPrepare; Layout.preferredWidth: 76; maximumLength: 4; text: server.shop.prepareMinutes; onTextEdited: shopBox.saved = false }
                            Item { Layout.fillWidth: true }
                        }
                        RowLayout {
                            spacing: 12
                            PinkButton {
                                text: "Сохранить"
                                onClicked: {
                                    shopBox.error = server.setShop({ name: shopName.text, phone: shopPhone.text, address: shopAddress.text,
                                                                     openHour: parseInt(shopOpen.text), closeHour: parseInt(shopClose.text),
                                                                     deliveryMinutes: parseInt(shopDelivery.text), prepareMinutes: parseInt(shopPrepare.text) })
                                    shopBox.saved = !shopBox.error.length
                                }
                            }
                            Text { visible: shopBox.saved; text: "✓ Сохранено"; color: window.ok; font.pixelSize: 13; font.bold: true }
                            Text { visible: shopBox.error.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; text: "⚠ " + shopBox.error; color: "#d0485b"; font.pixelSize: 13; font.bold: true }
                        }
                    }
                }
                Box {
                    Layout.fillWidth: true
                    implicitHeight: conn.implicitHeight + 28
                    ColumnLayout {
                        id: conn
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 6
                        Text { text: "Подключение телефона"; color: window.ink; font.pixelSize: 17; font.bold: true }
                        Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.ink; font.pixelSize: 13
                               text: "Телефон и компьютер должны быть в одной Wi-Fi сети. Приложение находит сервер само; если не нашло — введите в приложении (Профиль → Сервер) один из адресов:" }
                        Repeater { model: server.addresses; Text { required property string modelData; text: modelData; color: window.brand; font.pixelSize: 15; font.bold: true } }
                        Text { text: "Данные сервера: " + server.dataPath; color: window.muted; font.pixelSize: 12 }
                        Text { visible: !server.running; text: "Порт занят: " + server.error; color: "#d0485b"; font.pixelSize: 13 }
                    }
                }
                Box {
                    Layout.fillWidth: true
                    implicitHeight: bot.implicitHeight + 28
                    ColumnLayout {
                        id: bot
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 8
                        RowLayout {
                            Text { text: "Telegram-бот для кодов входа"; color: window.ink; font.pixelSize: 17; font.bold: true }
                            Pill { text: server.botStatus; good: server.botStatus.startsWith("работает") }
                        }
                        Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.ink; font.pixelSize: 13
                               text: "1. В Telegram откройте @BotFather, отправьте /newbot и придумайте имя.\n2. BotFather пришлёт токен — вставьте его ниже и нажмите «Сохранить».\nПока бота нет, код входа показывается прямо в приложении." }
                        RowLayout {
                            Input { id: token; Layout.fillWidth: true; echoMode: TextInput.Password
                                    placeholderText: server.botConfigured ? "токен сохранён — вставьте новый, чтобы заменить" : "токен от BotFather" }
                            PinkButton { text: "Сохранить"; enabled: token.text.length > 20; onClicked: { server.setBotToken(token.text); token.text = "" } }
                            PinkButton { visible: server.botConfigured; text: "Отключить"; on: false; onClicked: server.setBotToken("") }
                        }
                    }
                }
                Box {
                    Layout.fillWidth: true
                    implicitHeight: logCol.implicitHeight + 28
                    Column {
                        id: logCol
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 4
                        Text { text: "Журнал"; color: window.ink; font.pixelSize: 17; font.bold: true; bottomPadding: 4 }
                        Repeater { model: server.log; Text { required property string modelData; text: modelData; color: window.ink; font.pixelSize: 13; font.family: "Consolas" } }
                    }
                }
            }
        }
    }

    PanelDialog {
        id: confirmCancel
        property int number: 0
        function ask(n) { number = n; open() }
        title: "Отменить заказ № " + number + "?"
        standardButtons: Dialog.Yes | Dialog.No
        Text { text: "Покупатель увидит в приложении, что заказ отменён."; color: window.ink; font.pixelSize: 14 }
        onAccepted: server.setStatus(number, 4)
    }

    // ---------- сообщение об ошибке ----------
    PanelDialog {
        id: info
        function show(t) { infoText.text = t; open() }
        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Не получилось"
        standardButtons: Dialog.Ok
        Text { id: infoText; color: window.ink; font.pixelSize: 14 }
    }

    // ---------- новый цветок для конструктора ----------
    FileDialog {
        id: photoPicker
        title: "Фото цветка"
        nameFilters: ["Картинки (*.png *.jpg *.jpeg *.webp *.bmp)"]
        onAccepted: { newFlower.photo = selectedFile.toString(); newFlower.refresh() }
    }
    FileDialog {
        id: bouquetPhotoPicker
        property int target: -1   // -1 — фото для нового букета, иначе id букета из списка
        title: "Фото букета"
        nameFilters: ["Картинки (*.png *.jpg *.jpeg *.webp *.bmp)"]
        function pick(id) { target = id; open() }
        onAccepted: {
            if (target < 0) {
                newProduct.photo = selectedFile.toString()
            } else {
                const e = server.setProductPhoto(target, selectedFile.toString())
                if (e.length) info.show(e)
            }
        }
    }
    PanelDialog {
        id: newFlower
        property string photo: ""
        property bool submitted: false
        property string error: ""
        property var cut: ({})   // что получится из фото: {error, sprite, thumb}
        function openForm() {
            flowerName.text = ""; flowerPrice.text = ""; flowerGreen.checked = false; removeBg.checked = true
            tolerance.value = 18
            photo = ""; submitted = false; error = ""; cut = ({})
            open()
        }
        function refresh() {
            if (photo.length)
                cut = server.previewFlower(photo, removeBg.checked, Math.round(tolerance.value))
        }
        anchors.centerIn: Overlay.overlay
        width: 520
        modal: true
        title: "Новый цветок"
        ColumnLayout {
            width: parent.width
            spacing: 8
            Text { text: "Название"; color: window.muted; font.bold: true }
            Input { id: flowerName; Layout.fillWidth: true; maximumLength: 30; placeholderText: "Например, Ранункулюс" }
            Text { visible: newFlower.submitted && text.length > 0; color: "#d0485b"; font.pixelSize: 12
                   text: Validator.title(flowerName.text, 30) }
            Text { text: "Цена за стебель, BYN"; color: window.muted; font.bold: true }
            Input { id: flowerPrice; Layout.preferredWidth: 120; maximumLength: 3; placeholderText: "5" }
            Text { visible: newFlower.submitted && text.length > 0; color: "#d0485b"; font.pixelSize: 12
                   text: Validator.price(flowerPrice.text, 1, 999) }
            Check { id: flowerGreen; text: "  Это зелень (эвкалипт, папоротник…)" }
            RowLayout {
                spacing: 10
                PinkButton { text: newFlower.photo ? "Другое фото" : "Выбрать фото"; on: false; Layout.preferredWidth: 150; onClicked: photoPicker.open() }
                Check { id: removeBg; checked: true; text: "  Убрать фон"; onToggled: newFlower.refresh() }
            }
            // сразу видно, что получится: слева — фото в списке «Собери сам», справа — цветок в букете
            RowLayout {
                visible: newFlower.photo.length > 0
                spacing: 14
                Column {
                    spacing: 4
                    Rectangle {
                        width: 110; height: 110; radius: 16; color: window.page; border.color: window.line; clip: true
                        Image { anchors.fill: parent; anchors.margins: 2; fillMode: Image.PreserveAspectCrop; source: newFlower.cut.thumb || "" }
                    }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: "в списке"; color: window.muted; font.pixelSize: 11 }
                }
                Column {
                    spacing: 4
                    Rectangle {
                        width: 80; height: 110; radius: 16; color: window.soft2; clip: true
                        Image { anchors.fill: parent; anchors.margins: 4; fillMode: Image.PreserveAspectFit; mipmap: true; source: newFlower.cut.sprite || "" }
                    }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: "в букете"; color: window.muted; font.pixelSize: 11 }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: removeBg.checked
                    Text { text: "Насколько смело убирать фон"; color: window.muted; font.pixelSize: 12; font.bold: true }
                    Slider {
                        id: tolerance
                        Layout.fillWidth: true
                        from: 6; to: 45; stepSize: 1; value: 18
                        onPressedChanged: if (!pressed) newFlower.refresh()
                    }
                    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.muted; font.pixelSize: 11
                           text: "Остался фон вокруг цветка — двигайте вправо. Пропали лепестки — влево." }
                }
            }
            Text { visible: (newFlower.cut.error || "").length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; color: "#d0485b"; font.pixelSize: 12
                   text: "⚠ " + (newFlower.cut.error || "") }
            Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.muted; font.pixelSize: 12
                   text: "Лучше всего — цветок целиком, со стеблем, на ровном однотонном фоне (любого цвета)." }
            Text { visible: newFlower.error.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; color: "#d0485b"; font.pixelSize: 13; font.bold: true
                   text: "⚠ " + newFlower.error }
            RowLayout {
                Layout.topMargin: 6
                Item { Layout.fillWidth: true }
                PinkButton { text: "Отмена"; on: false; onClicked: newFlower.close() }
                PinkButton {
                    text: "Добавить"
                    onClicked: {
                        newFlower.submitted = true
                        newFlower.error = server.addFlower(flowerName.text, flowerPrice.text, flowerGreen.checked, newFlower.photo,
                                                           removeBg.checked, Math.round(tolerance.value))
                        if (!newFlower.error.length)
                            newFlower.close()
                    }
                }
            }
        }
    }

    // ---------- букет каталога: новый или правка ----------
    // Флорист вставляет настоящее фото букета, пишет название, описание и цену — состав и упаковку вводить не нужно
    PanelDialog {
        id: newProduct
        property int editId: -1              // -1 — новый букет, иначе id букета, который правят
        property var current: ({})
        property var occasions: []
        property string tag: ""
        property string error: ""
        property string photo: ""            // новое фото букета (file:///…)

        function openForm() {
            editId = -1; current = ({})
            productName.text = ""; productPrice.text = ""; productOld.text = ""; productDetails.text = ""
            productToday.checked = true; productHome.checked = true
            occasions = []; tag = ""; error = ""; photo = ""
            open()
        }
        function openEdit(p) {
            editId = p.id; current = p
            productName.text = p.name; productPrice.text = p.price; productOld.text = p.oldPrice > 0 ? p.oldPrice : ""
            productDetails.text = p.details
            productToday.checked = p.today; productHome.checked = p.home
            occasions = Array.from(p.occasions || []); tag = p.tag === "hit" || p.tag === "new" ? p.tag : ""
            error = ""; photo = ""
            open()
        }
        function toggleOccasion(o) {
            occasions = occasions.includes(o) ? occasions.filter(x => x !== o) : occasions.concat([o])
        }

        width: Math.min(window.width - 60, 820)
        title: editId < 0 ? "Новый букет" : "Букет «" + (current.name || "") + "»"

        RowLayout {
            width: parent.width
            spacing: 18

            // фото — главное в карточке букета
            ColumnLayout {
                Layout.preferredWidth: 260
                Layout.alignment: Qt.AlignTop
                spacing: 10
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 300
                    radius: 18; color: window.soft; clip: true
                    BouquetPreview { visible: !newProduct.photo && newProduct.editId >= 0; anchors.fill: parent; photoRadius: 18
                                     spec: newProduct.current.preview || ({}) }
                    Image { visible: newProduct.photo.length > 0; anchors.fill: parent; fillMode: Image.PreserveAspectCrop; mipmap: true
                            sourceSize.width: 800; source: newProduct.photo }
                    Text { visible: !newProduct.photo && newProduct.editId < 0; anchors.centerIn: parent; width: parent.width - 30; wrapMode: Text.WordWrap
                           horizontalAlignment: Text.AlignHCenter; text: "Выберите фото букета — так он будет выглядеть в каталоге"; color: window.muted; font.pixelSize: 13 }
                    TapHandler { onTapped: bouquetPhotoPicker.pick(-1) }
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }
                PinkButton { Layout.fillWidth: true; text: newProduct.photo || newProduct.editId >= 0 ? "Другое фото" : "📷 Фото букета"; onClicked: bouquetPhotoPicker.pick(-1) }
                Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; color: window.muted; font.pixelSize: 12
                       text: "Фото обрежется до квадрата по центру" }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: 8

                Text { text: "Название"; color: window.muted; font.bold: true }
                Input { id: productName; Layout.fillWidth: true; maximumLength: 40; placeholderText: "Например, «Утро в саду»" }
                Text { text: "Описание"; color: window.muted; font.bold: true }
                Input { id: productDetails; Layout.fillWidth: true; maximumLength: 60; placeholderText: "Например, 15 пионовидных роз в крафте" }
                Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: window.muted; font.pixelSize: 12
                       text: "По словам в названии и описании букет попадёт в разделы каталога: розы, пионы, тюльпаны, в коробке, в корзине." }
                RowLayout {
                    spacing: 12
                    ColumnLayout {
                        Text { text: "Цена, BYN"; color: window.muted; font.bold: true }
                        Input { id: productPrice; Layout.preferredWidth: 130; maximumLength: 5; placeholderText: "120" }
                    }
                    ColumnLayout {
                        Text { text: "Старая цена (для скидки)"; color: window.muted; font.bold: true }
                        Input { id: productOld; Layout.preferredWidth: 160; maximumLength: 5; placeholderText: "необязательно" }
                    }
                }

                Text { Layout.topMargin: 6; text: "Метка и повод (необязательно)"; color: window.muted; font.bold: true }
                RowLayout {
                    spacing: 8
                    Repeater {
                        model: [ { id: "", t: "Без метки" }, { id: "hit", t: "Хит" }, { id: "new", t: "Новинка" } ]
                        PinkButton { required property var modelData; text: modelData.t; on: newProduct.tag === modelData.id; onClicked: newProduct.tag = modelData.id }
                    }
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: [ { id: "bday", t: "День рождения" }, { id: "march", t: "8 марта" }, { id: "date", t: "Свидание" },
                                 { id: "sorry", t: "Извинения" }, { id: "wed", t: "Свадьба" } ]
                        PinkButton { required property var modelData; text: modelData.t; on: newProduct.occasions.includes(modelData.id); onClicked: newProduct.toggleOccasion(modelData.id) }
                    }
                }
                RowLayout {
                    spacing: 18
                    Check { id: productToday; text: "  Доставка сегодня" }
                    Check { id: productHome; text: "  Показывать на главной" }
                }

                Text { visible: newProduct.error.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; color: "#d0485b"; font.pixelSize: 13; font.bold: true
                       text: "⚠ " + newProduct.error }
                RowLayout {
                    Layout.topMargin: 6
                    Item { Layout.fillWidth: true }
                    PinkButton { text: "Отмена"; on: false; onClicked: newProduct.close() }
                    PinkButton {
                        text: newProduct.editId < 0 ? "Добавить" : "Сохранить"
                        onClicked: {
                            const form = {
                                name: productName.text, price: productPrice.text, oldPrice: productOld.text, details: productDetails.text,
                                tag: newProduct.tag, today: productToday.checked, home: productHome.checked, occasions: newProduct.occasions,
                                photoUrl: newProduct.photo }
                            newProduct.error = newProduct.editId < 0 ? server.addProduct(form) : server.editProduct(newProduct.editId, form)
                            if (!newProduct.error.length)
                                newProduct.close()
                        }
                    }
                }
            }
        }
    }
}
