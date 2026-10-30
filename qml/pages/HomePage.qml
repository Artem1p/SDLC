import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Главный экран (REQ-FUNC-002). Данные пока демонстрационные — каталог с сервера подключим позже.
Flickable {
    id: root
    signal openTab(int index)

    contentHeight: column.implicitHeight + 24
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    ColumnLayout {
        id: column
        x: Theme.gap
        width: root.width - 2 * Theme.gap
        spacing: 14

        // Шапка: логотип в левом верхнем углу
        RowLayout {
            Layout.topMargin: 12
            spacing: 6
            Image {
                source: "qrc:/qt/qml/FlowerBox/resources/images/logo.png"
                Layout.preferredWidth: 46; Layout.preferredHeight: 46
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
            Text {
                text: "FlowerBox"
                color: Theme.brand
                font.pixelSize: 26; font.italic: true; font.bold: true
            }
            Item { Layout.fillWidth: true }
            Repeater {
                model: ["🔔", "♡"]
                delegate: Rectangle {
                    required property string modelData
                    width: 40; height: 40; radius: 20
                    color: "white"
                    Text { anchors.centerIn: parent; text: parent.modelData; color: Theme.brand; font.pixelSize: 18 }
                }
            }
        }

        // Поиск
        Rectangle {
            Layout.fillWidth: true
            height: 46; radius: 23
            color: "white"
            TextField {
                anchors.fill: parent
                leftPadding: 18
                placeholderText: "Найти букет или цветок"
                placeholderTextColor: Theme.muted
                color: Theme.ink
                font.pixelSize: 15
                background: null
            }
        }

        // Напоминание о важной дате (REQ-FUNC-011)
        Card {
            Layout.fillWidth: true
            implicitHeight: 76
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12
                Rectangle {
                    width: 44; height: 50; radius: 12; color: "white"
                    border.color: Theme.line
                    Column {
                        anchors.fill: parent
                        Rectangle {
                            width: parent.width; height: 16; color: Theme.pink; radius: 12
                            Text { anchors.centerIn: parent; text: "НОЯ"; color: "white"; font.pixelSize: 10; font.bold: true }
                        }
                        Text { width: parent.width; text: "3"; horizontalAlignment: Text.AlignHCenter
                               color: Theme.brand; font.pixelSize: 20; font.bold: true }
                    }
                }
                ColumnLayout {
                    // ширина 1 — колонка занимает только остаток строки и не выталкивает кнопку
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Text { text: "У мамы день рождения 🎂"; color: Theme.ink; font.pixelSize: 14; font.bold: true
                           Layout.fillWidth: true; elide: Text.ElideRight }
                    Text { text: "через 4 дня — подберём букет?"; color: Theme.ink; font.pixelSize: 13
                           Layout.fillWidth: true; wrapMode: Text.WordWrap }
                }
                Button {
                    text: "Подобрать"
                    onClicked: root.openTab(1)
                    contentItem: Text { text: parent.text; color: "white"; font.pixelSize: 12; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { radius: 14; color: Theme.brand; implicitWidth: 92; implicitHeight: 30 }
                }
            }
        }

        // Баннер акции
        Rectangle {
            Layout.fillWidth: true
            height: 150; radius: 24
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: Theme.pink }
                GradientStop { position: 1; color: "#fbd3e0" }
            }
            Column {
                anchors { left: parent.left; top: parent.top; margins: 18 }
                spacing: 6
                Rectangle { width: tag.implicitWidth + 16; height: 22; radius: 10; color: "white"
                    Text { id: tag; anchors.centerIn: parent; text: "АКЦИЯ"; color: Theme.brand; font.pixelSize: 11; font.bold: true } }
                Text { text: "−20% на пионы"; color: "white"; font.pixelSize: 24; font.bold: true }
                Text { text: "только до воскресенья"; color: "white"; font.pixelSize: 13 }
            }
            Text { anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 18 }
                   text: "💐"; font.pixelSize: 72 }
        }

        SectionTitle { Layout.fillWidth: true; text: "По поводу"; link: "Все" }
        Row {
            spacing: 12
            Repeater {
                model: [ { e: "🎂", t: "День\nрождения", c: "#ffe3ec" }, { e: "💐", t: "8 Марта", c: "#fff0e2" },
                         { e: "💕", t: "Свидание", c: "#f1e6ff" }, { e: "🥺", t: "Извинение", c: "#e6f4ea" } ]
                delegate: Column {
                    required property var modelData
                    spacing: 6
                    width: 70
                    Rectangle { width: 60; height: 60; radius: 20; color: parent.modelData.c
                        anchors.horizontalCenter: parent.horizontalCenter
                        Text { anchors.centerIn: parent; text: parent.parent.modelData.e; font.pixelSize: 26 } }
                    Text { width: parent.width; text: parent.modelData.t; color: Theme.ink
                           font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap }
                }
            }
        }

        // Переход в конструктор
        Card {
            Layout.fillWidth: true
            implicitHeight: 70
            border.color: Theme.pink
            RowLayout {
                anchors.fill: parent
                anchors.margins: 14
                Text { text: "💐"; font.pixelSize: 28 }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text { text: "Собери свой букет"; color: Theme.ink; font.pixelSize: 15; font.bold: true }
                    Text { text: "из любых цветов и упаковки"; color: Theme.muted; font.pixelSize: 12 }
                }
                Text { text: "›"; color: Theme.brand; font.pixelSize: 28 }
            }
            TapHandler { onTapped: root.openTab(2) }
        }
    }
}
