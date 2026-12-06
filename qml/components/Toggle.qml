import QtQuick
import QtQuick.Controls
import FlowerBox

// Переключатель в розовом стиле
Switch {
    id: toggle
    padding: 0
    indicator: Rectangle {
        implicitWidth: 46; implicitHeight: 28; radius: 14
        color: toggle.checked ? Theme.brand : Theme.soft2
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            x: toggle.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 22; height: 22; radius: 11; color: "white"
            Behavior on x { NumberAnimation { duration: 120 } }
        }
    }
}
