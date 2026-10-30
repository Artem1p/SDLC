import QtQuick
import FlowerBox

// Заглушка вкладки «Корзина» (REQ-FUNC-008)
Item {
    Column {
        anchors.centerIn: parent
        spacing: 8
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "🧺"; font.pixelSize: 56 }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Корзина пуста"; color: Theme.ink; font.pixelSize: 22; font.bold: true }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "загляни в каталог или собери букет сам"; color: Theme.muted; font.pixelSize: 14 }
    }
}
