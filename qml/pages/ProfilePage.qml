import QtQuick
import FlowerBox

// Заглушка вкладки «Профиль» (REQ-FUNC-011, REQ-FUNC-012, REQ-FUNC-014)
Item {
    Column {
        anchors.centerIn: parent
        spacing: 8
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 84; height: 84; radius: 42
            gradient: Gradient { GradientStop { position: 0; color: "#fbc6d6" } GradientStop { position: 1; color: Theme.pinkLight } }
            Text { anchors.centerIn: parent; text: "А"; color: "white"; font.pixelSize: 36; font.bold: true }
        }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Профиль"; color: Theme.ink; font.pixelSize: 22; font.bold: true }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "бонусы, избранное и важные даты — скоро"; color: Theme.muted; font.pixelSize: 14 }
    }
}
