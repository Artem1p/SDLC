import QtQuick
import FlowerBox

// Живая карусель вкладок (REQ-INT-002): 5 вкладок, видно 3, остальные листаются свайпом
Rectangle {
    id: root
    property int currentIndex: 0
    property int badge: 0   // число товаров на вкладке «Корзина»
    readonly property var tabs: [
        { title: "Главная", icon: "home" },
        { title: "Каталог", icon: "catalog" },
        { title: "Собрать", icon: "builder" },
        { title: "Корзина", icon: "cart" },
        { title: "Профиль", icon: "profile" }
    ]

    implicitHeight: 70
    radius: 35
    color: "white"
    clip: true

    // Обычная лента: остаётся там, где её отпустили; сдвигается сама, только если открытая вкладка за краем
    Flickable {
        id: list
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: row.width
        contentHeight: height
        // при запуске ширина появляется позже, чем задаётся вкладка
        onWidthChanged: root.showCurrent()

        Row {
            id: row
            Repeater {
                model: root.tabs
                delegate: Item {
            id: tab
            required property int index
            required property var modelData
            readonly property bool active: index === root.currentIndex
            width: list.width / 3
            height: list.height

            Rectangle {
                id: pill
                anchors.centerIn: parent
                width: 92; height: 56; radius: 24
                scale: tab.active ? 1.06 : 1
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: tab.active ? Theme.pinkLight : "transparent" }
                    GradientStop { position: 1; color: tab.active ? Theme.brand : "transparent" }
                }
                Behavior on scale { NumberAnimation { duration: 180 } }

                Column {
                    anchors.centerIn: parent
                    spacing: 3
                    Image {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 22; height: 22
                        sourceSize: Qt.size(44, 44)
                        source: "qrc:/qt/qml/FlowerBox/resources/icons/" + tab.modelData.icon + (tab.active ? "_on" : "") + ".svg"
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: tab.modelData.title
                        color: tab.active ? "white" : Theme.muted
                        font.pixelSize: 11; font.bold: true
                    }
                }

                Rectangle {
                    id: badgeDot
                    visible: tab.modelData.icon === "cart" && root.badge > 0
                    x: pill.width / 2 + 6; y: 5
                    width: Math.max(17, badgeText.implicitWidth + 8); height: 17; radius: 9
                    color: tab.active ? "white" : Theme.brand
                    // число «подпрыгивает», когда в корзине что-то изменилось
                    SequentialAnimation {
                        id: badgePop
                        NumberAnimation { target: badgeDot; property: "scale"; to: 1.7; duration: 120; easing.type: Easing.OutCubic }
                        NumberAnimation { target: badgeDot; property: "scale"; to: 1; duration: 320; easing.type: Easing.OutBack }
                    }
                    Connections { target: root; function onBadgeChanged() { if (tab.modelData.icon === "cart") badgePop.restart() } }
                    Text {
                        id: badgeText
                        anchors.centerIn: parent
                        text: root.badge
                        color: tab.active ? Theme.brand : "white"
                        font.pixelSize: 10; font.bold: true
                    }
                }
            }
            TapHandler { onTapped: root.currentIndex = tab.index }
        }
            }
        }
    }

    // Мягкое затухание у края, за которым есть скрытые вкладки
    Rectangle {
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 28
        visible: !list.atXBeginning
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.2; color: "white" }
            GradientStop { position: 1; color: "#00ffffff" }
        }
    }
    Rectangle {
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        width: 28
        visible: !list.atXEnd
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#00ffffff" }
            GradientStop { position: 0.8; color: "white" }
        }
    }

    // Где в окне вкладка «Корзина» (если она за краем ленты — у этого края): сюда «летит» добавленный букет
    function cartPoint() {
        const w = list.width / 3
        const x = Math.max(20, Math.min(list.width - 20, 3 * w + w / 2 - list.contentX))
        return list.mapToItem(null, x, list.height / 2)
    }

    // Активная вкладка всегда в зоне видимости: если она за краем, сдвигаем ленту ровно на неё
    function showCurrent() {
        const w = list.width / 3
        if (w <= 0)
            return
        const left = currentIndex * w
        if (left < list.contentX)
            list.contentX = left
        else if (left + w > list.contentX + list.width)
            list.contentX = left + w - list.width
    }
    onCurrentIndexChanged: showCurrent()
    Component.onCompleted: Qt.callLater(showCurrent)
}
