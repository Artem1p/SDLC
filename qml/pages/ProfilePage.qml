import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вкладка «Профиль»: бонусы, избранное, важные даты, заказы, настройки (REQ-FUNC-010, REQ-FUNC-011)
Flickable {
    id: root
    required property Shop shop
    property int section: 0   // 0 — избранное, 1 — даты, 2 — заказы

    contentHeight: column.implicitHeight + 24
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    ColumnLayout {
        id: column
        x: Theme.gap
        width: root.width - 2 * Theme.gap
        spacing: 14

        // Имя и аватар
        RowLayout {
            Layout.topMargin: 14
            Layout.fillWidth: true
            spacing: 12
            Rectangle {
                width: 62; height: 62; radius: 31
                border.color: "white"; border.width: 3
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.pink }
                    GradientStop { position: 1; color: Theme.pinkLight }
                }
                Text { anchors.centerIn: parent; text: (UserData.displayName || "Г").charAt(0).toUpperCase(); color: "white"; font.pixelSize: 26; font.bold: true }
            }
            Column {
                Layout.fillWidth: true
                Text { text: UserData.displayName; color: Theme.ink; font.pixelSize: 20; font.bold: true }
                Text { text: UserData.loggedIn ? UserData.phone : "войдите, чтобы видеть заказы на любом телефоне"; color: Theme.muted; font.pixelSize: 12 }
            }
            Rectangle {
                width: 44; height: 44; radius: 22; color: Theme.card
                Image { anchors.centerIn: parent; width: 20; height: 20; sourceSize: Qt.size(40, 40)
                        source: "qrc:/qt/qml/FlowerBox/resources/icons/edit.svg" }
                TapHandler { onTapped: Nav.open(UserData.loggedIn ? "edit" : "login", {}) }
            }
        }

        // Мои покупки — по настоящим заказам
        Rectangle {
            readonly property real spent: root.shop.orders.reduce((s, o) => s + (o.total || 0), 0)
            Layout.fillWidth: true
            implicitHeight: summary.implicitHeight + 32
            radius: 24
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "#d9658f" }
                GradientStop { position: 1; color: Theme.pink }
            }
            Text {
                anchors { right: parent.right; top: parent.top; margins: 14 }
                text: "FlowerBox"; color: "#ccffffff"; font.pixelSize: 20; font.italic: true; font.bold: true
            }
            ColumnLayout {
                id: summary
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 16 }
                spacing: 6
                Text { text: "МОИ ПОКУПКИ"; color: "white"; font.pixelSize: 11; font.bold: true }
                Text { text: Theme.money(parent.parent.spent); color: "white"; font.pixelSize: 30; font.bold: true }
                Text { text: "Промокод FLOWER10 даёт −10% на заказ"; color: "white"; font.pixelSize: 12 }
            }
        }

        // Переключатель разделов; число рядом с названием — сколько в разделе
        Rectangle {
            Layout.fillWidth: true
            height: 44; radius: 16
            color: Theme.soft
            Row {
                anchors.fill: parent
                anchors.margins: 4
                Repeater {
                    model: [ { t: "Избранное", n: root.shop.favorites.count }, { t: "Даты", n: UserData.dates.length },
                             { t: "Заказы", n: root.shop.orders.length } ]
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        width: parent.width / 3; height: parent.height; radius: 12
                        color: root.section === index ? "white" : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: modelData.t + (modelData.n ? "  " + modelData.n : "")
                            color: root.section === index ? Theme.brand : Theme.muted
                            font.pixelSize: 13; font.bold: true
                        }
                        TapHandler { onTapped: root.section = index }
                    }
                }
            }
        }

        // ---------- избранное ----------
        GridLayout {
            visible: root.section === 0
            Layout.fillWidth: true
            columns: 2
            rowSpacing: 12; columnSpacing: 12
            Repeater {
                model: root.shop.favorites
                delegate: ProductCard {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    compact: true
                    onFavoriteClicked: root.shop.toggleFavorite(productId)
                    onAddClicked: root.shop.addToCart(productId)
                }
            }
        }
        Text {
            visible: root.section === 0 && root.shop.favorites.count === 0
            Layout.fillWidth: true
            Layout.topMargin: 10
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: "Пока пусто — нажми ♡ на букете в каталоге"
            color: Theme.muted; font.pixelSize: 14
        }

        // ---------- важные даты ----------
        Repeater {
            model: root.section === 1 ? UserData.dates : []
            delegate: Card {
                id: dateCard
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: 74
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
                                Text { anchors.centerIn: parent; text: Theme.monthShort[dateCard.modelData.month - 1]; color: "white"; font.pixelSize: 10; font.bold: true }
                            }
                            Text { width: parent.width; text: dateCard.modelData.day; horizontalAlignment: Text.AlignHCenter
                                   color: Theme.brand; font.pixelSize: 20; font.bold: true }
                        }
                    }
                    Column {
                        Layout.fillWidth: true
                        Text { text: dateCard.modelData.who + " · " + dateCard.modelData.what; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                        Text { text: Theme.daysUntil(dateCard.modelData.month, dateCard.modelData.day); color: Theme.muted; font.pixelSize: 12 }
                    }
                    // напоминание включается для каждой даты отдельно
                    Toggle {
                        checked: dateCard.modelData.on
                        onToggled: {
                            const list = UserData.dates.slice()
                            list[dateCard.index] = Object.assign({}, list[dateCard.index], { on: checked })
                            UserData.setDates(list)
                        }
                    }
                }
                TapHandler {
                    onLongPressed: {
                        const list = UserData.dates.slice()
                        list.splice(dateCard.index, 1)
                        UserData.setDates(list)
                    }
                }
            }
        }
        PrimaryButton {
            visible: root.section === 1
            Layout.fillWidth: true
            secondary: true
            text: "+ Добавить дату"
            onClicked: addDate.open()
        }
        Text {
            visible: root.section === 1
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: "Напомним заранее и подберём букет. Удалить дату — долгое нажатие"
            color: Theme.muted; font.pixelSize: 12
        }

        // ---------- заказы ----------
        Repeater {
            model: root.section === 2 ? root.shop.orders : []
            delegate: Card {
                id: orderCard
                required property var modelData
                readonly property int stage: UserData.orderStage(modelData)
                Layout.fillWidth: true
                implicitHeight: 104
                border.color: stage < 3 ? Theme.pink : Theme.line
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 12
                    Rectangle {
                        Layout.preferredWidth: 80
                        Layout.preferredHeight: 80
                        radius: 16
                        color: Theme.soft
                        BouquetPreview {
                            anchors.fill: parent
                            photoRadius: 16
                            spec: orderCard.modelData.preview || ({})
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        Text { text: "№" + orderCard.modelData.number + " · " + orderCard.modelData.date; color: Theme.muted; font.pixelSize: 11; font.bold: true }
                        Text { Layout.fillWidth: true; text: orderCard.modelData.title; elide: Text.ElideRight; color: Theme.ink; font.pixelSize: 14; font.bold: true }
                        Rectangle {
                            width: statusText.implicitWidth + 14; height: 20; radius: 10
                            color: orderCard.stage < 3 ? Theme.soft : Theme.okSoft
                            Text { id: statusText; anchors.centerIn: parent
                                   text: orderCard.stage < 3 ? UserData.stageNames[orderCard.stage] + " · " + orderCard.modelData.slot
                                         : orderCard.stage === UserData.cancelled ? "Отменён" : "Доставлен"
                                   color: orderCard.stage < 3 ? Theme.brand : orderCard.stage === UserData.cancelled ? Theme.muted : Theme.ok
                                   font.pixelSize: 10; font.bold: true }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { Layout.fillWidth: true; text: Theme.money(orderCard.modelData.total); color: Theme.brand; font.pixelSize: 15; font.bold: true }
                            Text {
                                visible: orderCard.stage < 3
                                text: "Следить ›"; color: Theme.brand; font.pixelSize: 12; font.bold: true
                                TapHandler { onTapped: Nav.open("tracking", { orderNumber: orderCard.modelData.number }) }
                            }
                            Text {
                                visible: orderCard.stage >= 3
                                text: "Подробнее ›"; color: Theme.brand; font.pixelSize: 12; font.bold: true
                                TapHandler { onTapped: Nav.open("tracking", { orderNumber: orderCard.modelData.number }) }
                            }
                        }
                    }
                }
            }
        }

        // ---------- настройки ----------
        Card {
            Layout.fillWidth: true
            Layout.topMargin: 6
            implicitHeight: menu.implicitHeight + 12
            Column {
                id: menu
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 6 }
                Repeater {
                    model: [
                        { e: "📍", t: "Мои адреса", page: "addresses" },
                        { e: "💳", t: "Способы оплаты", page: "payments" },
                        { e: "🔔", t: "Уведомления", page: "settings" },
                        { e: "💬", t: "Поддержка", page: "support" },
                        { e: "🖥", t: root.shop.api.online ? "Сервер · подключён" : "Сервер · нет связи", page: "server" },
                        { e: "🌸", t: "О приложении", page: "about" },
                        { e: "📄", t: "Политика конфиденциальности", page: "policy" }
                    ]
                    delegate: Item {
                        required property var modelData
                        width: menu.width
                        height: 52
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 12
                            spacing: 12
                            Rectangle { width: 34; height: 34; radius: 11; color: Theme.soft; Text { anchors.centerIn: parent; text: modelData.e; font.pixelSize: 15 } }
                            Text { Layout.fillWidth: true; text: modelData.t; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                            Text { text: "›"; color: Theme.muted; font.pixelSize: 24 }
                        }
                        TapHandler { onTapped: Nav.open(modelData.page, {}) }
                    }
                }
            }
        }
        PrimaryButton {
            Layout.fillWidth: true
            secondary: true
            text: UserData.loggedIn ? "Выйти" : "Войти"
            onClicked: {
                if (UserData.loggedIn) {
                    UserData.loggedIn = false
                    root.shop.logout()
                }
                Nav.open("login", {})
            }
        }
        // требование App Store и Google Play: аккаунт можно удалить прямо в приложении
        Text {
            visible: UserData.loggedIn
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 4
            text: "Удалить аккаунт"; color: Theme.warn; font.pixelSize: 13; font.bold: true
            TapHandler { onTapped: deleteAccount.open() }
        }
    }

    Sheet {
        id: deleteAccount
        property string error: ""
        property bool waiting: false
        onOpened: { error = ""; waiting = false }
        Connections {
            target: root.shop
            function onAccountDeleted(ok, err) {
                deleteAccount.waiting = false
                if (!ok) {
                    deleteAccount.error = err
                    return
                }
                UserData.forget()
                deleteAccount.close()
                root.shop.notify("Аккаунт удалён")
            }
        }
        contentItem: ColumnLayout {
            spacing: 12
            Text { text: "Удалить аккаунт?"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Text {
                Layout.fillWidth: true; wrapMode: Text.WordWrap
                text: "Удалим имя, номер телефона, пароль и вход через Telegram. Ваши заказы останутся у магазина без привязки к номеру. Отменить это нельзя."
                color: Theme.ink; font.pixelSize: 14
            }
            Text { visible: deleteAccount.error.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; text: "⚠ " + deleteAccount.error; color: Theme.warn; font.pixelSize: 13; font.bold: true }
            PrimaryButton {
                Layout.fillWidth: true
                enabled: !deleteAccount.waiting
                text: deleteAccount.waiting ? "Удаляем…" : "Удалить навсегда"
                onClicked: { deleteAccount.waiting = true; root.shop.deleteAccount() }
            }
            PrimaryButton { Layout.fillWidth: true; secondary: true; text: "Отмена"; onClicked: deleteAccount.close() }
        }
    }

    // Новая важная дата
    Sheet {
        id: addDate
        property int month: 1
        property bool submitted: false
        onOpened: { who.text = ""; what.text = ""; day.text = ""; month = new Date().getMonth() + 1; submitted = false }
        contentItem: ColumnLayout {
            spacing: 12
            Text { text: "Важная дата"; color: Theme.ink; font.pixelSize: 20; font.bold: true }
            Field { id: who; label: "Кто"; placeholder: "Например, Сестра"; maximumLength: 30; error: Validator.title(text, 30); showErrors: addDate.submitted }
            Field { id: what; label: "Повод"; placeholder: "день рождения"; maximumLength: 30; error: Validator.optional(text, 30); showErrors: addDate.submitted }
            Field { id: day; label: "День"; placeholder: "1–31"; inputHints: Qt.ImhDigitsOnly; maximumLength: 2; error: Validator.dayOfMonth(text, addDate.month); showErrors: addDate.submitted }
            Text { text: "Месяц"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: Theme.monthShort
                    delegate: Chip {
                        required property string modelData
                        required property int index
                        implicitWidth: 52; implicitHeight: 32
                        text: modelData
                        selected: addDate.month === index + 1
                        onClicked: addDate.month = index + 1
                    }
                }
            }
            PrimaryButton {
                Layout.fillWidth: true
                readonly property int d: parseInt(day.text)
                text: "Сохранить"
                onClicked: {
                    addDate.submitted = true
                    if (!who.valid || !what.valid || !day.valid)
                        return
                    UserData.setDates(UserData.dates.concat([{ month: addDate.month, day: d, who: who.text.trim(),
                                                               what: what.text.trim() || "день рождения", on: true }]))
                    addDate.close()
                }
            }
        }
    }
}
