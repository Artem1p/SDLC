import QtQuick
import QtQuick.Layouts
import FlowerBox

// Экран поверх вкладок: кнопка «назад», заголовок, действие справа и содержимое
Rectangle {
    id: page
    property alias title: titleText.text
    property alias subtitle: subtitleText.text
    property string action: ""
    signal actionClicked()
    default property alias content: body.data

    color: Theme.page

    RowLayout {
        id: header
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.gap; topMargin: 12 }
        spacing: 12
        Rectangle {
            width: 40; height: 40; radius: 20
            color: Theme.card
            Text { anchors.centerIn: parent; anchors.horizontalCenterOffset: -1; text: "‹"; color: Theme.brand; font.pixelSize: 28; font.bold: true }
            TapHandler { onTapped: Nav.back() }
        }
        Column {
            Layout.fillWidth: true
            Text { id: titleText; color: Theme.ink; font.pixelSize: 22; font.bold: true }
            Text { id: subtitleText; visible: text.length > 0; color: Theme.ok; font.pixelSize: 12; font.bold: true }
        }
        Text {
            visible: page.action.length > 0
            text: page.action
            color: Theme.brand; font.pixelSize: 13; font.bold: true
            TapHandler { onTapped: page.actionClicked() }
        }
    }

    Item {
        id: body
        anchors { left: parent.left; right: parent.right; top: header.bottom; bottom: parent.bottom; topMargin: 12 }
    }
}
