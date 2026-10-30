import QtQuick
import QtQuick.Controls
import FlowerBox

// Счётчик «− N +»
Rectangle {
    id: root
    property int value: 0
    property int minimum: 0
    property int maximum: 99
    signal decrement()
    signal increment()

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 38
    radius: 14
    color: Theme.soft

    component StepButton: AbstractButton {
        property string sign
        width: 32; height: 32
        opacity: enabled ? 1 : 0.35
        background: Rectangle { radius: 11; color: "white" }
        contentItem: Text {
            text: parent.sign
            color: Theme.brand
            font.pixelSize: 18; font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 4
        StepButton { sign: "−"; enabled: root.value > root.minimum; onClicked: root.decrement() }
        Text {
            width: 26; height: 32
            text: root.value
            color: Theme.ink
            font.pixelSize: 15; font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        StepButton { sign: "+"; enabled: root.value < root.maximum; onClicked: root.increment() }
    }
}
