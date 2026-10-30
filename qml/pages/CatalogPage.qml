import QtQuick
import FlowerBox

// Заглушка вкладки «Каталог» (REQ-FUNC-003) — экран делается в следующей итерации
Item {
    Column {
        anchors.centerIn: parent
        spacing: 8
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "🌷"; font.pixelSize: 56 }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Каталог"; color: Theme.ink; font.pixelSize: 22; font.bold: true }
        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "скоро здесь появятся букеты"; color: Theme.muted; font.pixelSize: 14 }
    }
}
