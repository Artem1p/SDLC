import QtQuick
import QtQuick.Controls
import FlowerBox

// Главная кнопка экрана: розовый градиент, белый текст; secondary — светлая
Button {
    id: button
    property bool secondary: false

    implicitHeight: 50
    font.pixelSize: 15
    font.bold: true

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.secondary ? Theme.brand : "white"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 18
        opacity: button.enabled ? 1 : 0.45
        color: Theme.soft
        gradient: button.secondary ? null : brandGradient
        Gradient {
            id: brandGradient
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Theme.pinkLight }
            GradientStop { position: 1; color: Theme.brand }
        }
        scale: button.down ? 0.97 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
}
