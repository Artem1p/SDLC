import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Поддержка: чат с флористом магазина. Сообщения можно писать всегда: при отсутствии сети они
// сохраняются в очереди и автоматически доставляются на сервер, как только связь восстановится.
SubPage {
    id: root
    required property Shop shop
    readonly property bool live: shop.api.online
    readonly property var greeting: ({ mine: false, text: "Здравствуйте! Напишите вопрос о заказе, букете или доставке — флорист ответит здесь.", time: "" })
    readonly property var messages: [greeting].concat(
        shop.chat.map(m => ({
            mine: m.from === "client",
            text: m.text,
            time: Qt.formatTime(new Date(m.time), "hh:mm") + (m.pending ? " · отправится при подключении" : (m.from === "client" ? " ✓" : ""))
        })))

    title: "Поддержка"
    subtitle: live ? "● флорист на связи" : "чат с флористом магазина"

    function send(text) {
        text = text.trim()
        error.text = ""
        if (!text.length)
            return
        if (text.length > 1000) {
            error.text = "Сообщение слишком длинное — до 1000 символов"
            return
        }
        if (shop.sendChat(text, UserData.loggedIn ? UserData.name : ""))
            input.text = ""
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        ListView {
            id: chat
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 10
            model: root.messages
            header: Item {
                width: chat.width; height: 34
                Rectangle {
                    anchors.centerIn: parent
                    width: day.implicitWidth + 20; height: 22; radius: 11; color: Theme.soft
                    Text { id: day; anchors.centerIn: parent; text: "Сегодня"; color: Theme.muted; font.pixelSize: 11; font.bold: true }
                }
            }
            onCountChanged: Qt.callLater(positionViewAtEnd)
            delegate: Item {
                id: msg
                required property var modelData
                width: chat.width
                height: bubble.height
                Rectangle {
                    id: bubble
                    x: msg.modelData.mine ? parent.width - width - Theme.gap : Theme.gap
                    width: Math.min(body.implicitWidth + 28, chat.width * 0.78)
                    height: body.implicitHeight + 22
                    radius: 18
                    color: msg.modelData.mine ? Theme.brand : Theme.card
                    Column {
                        id: body
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12; topMargin: 10 }
                        spacing: 4
                        Text { width: parent.width; text: msg.modelData.text; wrapMode: Text.WordWrap; color: msg.modelData.mine ? "white" : Theme.ink; font.pixelSize: 14 }
                        Text { visible: msg.modelData.time.length > 0; anchors.right: parent.right; text: msg.modelData.time; color: msg.modelData.mine ? "#ddffffff" : Theme.muted; font.pixelSize: 10 }
                    }
                }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            leftMargin: Theme.gap
            orientation: ListView.Horizontal
            spacing: 8
            clip: true
            model: ["Где мой заказ?", "Изменить адрес", "Поменять время", "Добавить к букету"]
            delegate: Chip { required property string modelData; text: modelData; implicitHeight: 34; onClicked: root.send(modelData) }
        }

        Text {
            id: error
            visible: text.length > 0
            Layout.fillWidth: true
            Layout.leftMargin: Theme.gap
            Layout.rightMargin: Theme.gap
            wrapMode: Text.WordWrap
            color: Theme.warn; font.pixelSize: 12; font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.gap
            Layout.rightMargin: Theme.gap
            Layout.bottomMargin: 14
            spacing: 10
            Rectangle {
                Layout.fillWidth: true
                height: 48; radius: 24; color: Theme.card
                border.color: input.activeFocus ? Theme.pink : Theme.line; border.width: 1.5
                TextField {
                    id: input
                    anchors.fill: parent
                    leftPadding: 18
                    placeholderText: "Написать сообщение…"
                    placeholderTextColor: "#c9a9b5"
                    maximumLength: 1000
                    color: Theme.ink; font.pixelSize: 15
                    background: null
                    onAccepted: root.send(text)
                    onTextEdited: error.text = ""
                }
            }
            Rectangle {
                width: 48; height: 48; radius: 24
                opacity: input.text.trim().length ? 1 : 0.5
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.pinkLight }
                    GradientStop { position: 1; color: Theme.brand }
                }
                Text { anchors.centerIn: parent; text: "➤"; color: "white"; font.pixelSize: 18 }
                TapHandler { onTapped: root.send(input.text) }
            }
        }
    }
}
