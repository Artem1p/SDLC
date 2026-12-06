import QtQuick
import FlowerBox

// Выбираемый «пилюлей» вариант: категория, сортировка, время доставки
Rectangle {
    id: chip
    property alias text: label.text
    property bool selected: false
    signal clicked()

    implicitWidth: label.implicitWidth + 30
    implicitHeight: 38
    radius: 19
    color: selected ? Theme.brand : Theme.card
    border.width: selected ? 0 : 1.5
    border.color: Theme.line
    Behavior on color { ColorAnimation { duration: 150 } }

    Text {
        id: label
        anchors.centerIn: parent
        color: chip.selected ? "white" : Theme.ink
        font.pixelSize: 13; font.bold: true
    }
    TapHandler { onTapped: chip.clicked() }
}
