import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Приветственные экраны при первом запуске; листаются свайпом
Rectangle {
    id: root
    signal finished()

    readonly property var slides: [
        { e: "", t: "Цветы с любовью", n: "Свежие букеты с доставкой по городу — для самых близких" },
        { e: "💐", t: "Собери свой букет", n: "Выбери цветы, расположение, упаковку и цвет — увидишь букет сразу" },
        { e: "🔔", t: "Не забудь о важном", n: "Напомним о днях рождения заранее и подберём букет по поводу" }
    ]

    gradient: Gradient {
        GradientStop { position: 0; color: "#fff3f7" }
        GradientStop { position: 1; color: Theme.soft2 }
    }

    Text {
        anchors { right: parent.right; top: parent.top; margins: Theme.gap; topMargin: 18 }
        text: "Пропустить"; color: Theme.muted; font.pixelSize: 14; font.bold: true
        TapHandler { onTapped: root.finished() }
    }

    SwipeView {
        id: view
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: dots.top; topMargin: 50 }
        Repeater {
            model: root.slides
            delegate: Item {
                id: slide
                required property var modelData
                required property int index
                ColumnLayout {
                    anchors.centerIn: parent
                    width: parent.width - 2 * 36
                    spacing: 14
                    Image {
                        visible: slide.index === 0
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 240; Layout.preferredHeight: 240
                        fillMode: Image.PreserveAspectFit; mipmap: true
                        source: "qrc:/qt/qml/FlowerBox/resources/images/logo.png"
                    }
                    Rectangle {
                        visible: slide.index > 0
                        Layout.alignment: Qt.AlignHCenter
                        width: 200; height: 200; radius: 100; color: "#80ffffff"
                        Text { anchors.centerIn: parent; text: slide.modelData.e; font.pixelSize: 96 }
                    }
                    Text { Layout.alignment: Qt.AlignHCenter; text: "FlowerBox"; color: Theme.brand; font.pixelSize: 40; font.italic: true; font.bold: true }
                    Text { Layout.alignment: Qt.AlignHCenter; text: slide.modelData.t; color: Theme.ink; font.pixelSize: 24; font.bold: true }
                    Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                           text: slide.modelData.n; color: Theme.muted; font.pixelSize: 15 }
                }
            }
        }
    }

    Row {
        id: dots
        anchors { horizontalCenter: parent.horizontalCenter; bottom: next.top; bottomMargin: 22 }
        spacing: 6
        Repeater {
            model: root.slides.length
            Rectangle {
                required property int index
                width: index === view.currentIndex ? 22 : 7; height: 7; radius: 4
                color: index === view.currentIndex ? Theme.brand : "white"
                Behavior on width { NumberAnimation { duration: 150 } }
            }
        }
    }

    PrimaryButton {
        id: next
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Theme.gap; bottomMargin: 30 }
        implicitHeight: 54
        text: view.currentIndex === root.slides.length - 1 ? "Начать" : "Далее"
        onClicked: view.currentIndex === root.slides.length - 1 ? root.finished() : view.incrementCurrentIndex()
    }
}
