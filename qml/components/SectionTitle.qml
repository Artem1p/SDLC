import QtQuick
import FlowerBox

Item {
    property alias text: title.text
    property string link: ""
    implicitHeight: 34

    Text {
        id: title
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.ink
        font.pixelSize: 17; font.bold: true
    }
    Text {
        visible: parent.link.length > 0
        text: parent.link
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.brand
        font.pixelSize: 13; font.bold: true
    }
}
