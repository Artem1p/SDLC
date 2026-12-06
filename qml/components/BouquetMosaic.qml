import QtQuick
import FlowerBox

// Букет сверху (BouquetBuilder.mosaic): каждый стебель — точка цвета своего цветка, зелень — листья
// по краю, вокруг — упаковка выбранного цвета. Видно не сами цветы, а как они расположены.
Item {
    id: root
    property var spec: ({})
    readonly property real k: Math.min(width, height) / 200   // холст 200×200
    readonly property string pack: spec.pack || "paper"
    readonly property color packColor: spec.packColor || "#f6c1d1"

    // Объём: букет слегка наклонён к зрителю и покачивается; пальцем его можно повернуть,
    // после отпускания он плавно возвращается.
    property real dragX: 0                 // наклон от пальца, градусы
    property real dragY: 0
    property real sway: 0                  // покачивание −1…1
    property int shownDots: 0              // сколько точек уже было — новые «выскакивают»
    onSpecChanged: Qt.callLater(() => root.shownDots = (root.spec.dots || []).length)

    SequentialAnimation on sway {
        running: root.visible && !drag.active
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 2600; easing.type: Easing.InOutSine }
        NumberAnimation { to: -1; duration: 2600; easing.type: Easing.InOutSine }
    }
    Behavior on dragX { enabled: !drag.active; SpringAnimation { spring: 2.2; damping: 0.22 } }
    Behavior on dragY { enabled: !drag.active; SpringAnimation { spring: 2.2; damping: 0.22 } }
    DragHandler {
        id: drag
        target: null
        onTranslationChanged: {
            root.dragY = Math.max(-38, Math.min(38, translation.x * 0.45))
            root.dragX = Math.max(-38, Math.min(38, -translation.y * 0.45))
        }
        onActiveChanged: if (!active) { root.dragX = 0; root.dragY = 0 }
    }

    // тень под букетом
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.5 + 84 * root.k
        width: 150 * root.k; height: 22 * root.k; radius: height / 2
        color: "#30b8406f"
    }

    Item {
        id: canvas
        width: 200 * root.k; height: width
        anchors.centerIn: parent
        transform: [
            Rotation { origin.x: canvas.width / 2; origin.y: canvas.height / 2; axis { x: 1; y: 0; z: 0 }
                       angle: 16 + root.dragX + 3 * root.sway },
            Rotation { origin.x: canvas.width / 2; origin.y: canvas.height / 2; axis { x: 0; y: 1; z: 0 }
                       angle: root.dragY + 7 * root.sway }
        ]

        // упаковка: бумага и корзина — круг, коробка — квадрат
        Rectangle {
            anchors.centerIn: parent
            width: 192 * root.k; height: width
            radius: root.pack === "box" ? 30 * root.k : width / 2
            color: root.pack === "basket" ? "#c99a68" : root.packColor
            border.color: Qt.darker(color, 1.18); border.width: 2 * root.k
            // плетение корзины — второе кольцо
            Rectangle {
                visible: root.pack === "basket"
                anchors.centerIn: parent
                width: parent.width - 16 * root.k; height: width; radius: width / 2
                color: "transparent"; border.color: "#a77b4f"; border.width: 2 * root.k
            }
            Rectangle {
                anchors.centerIn: parent
                width: parent.width - (root.pack === "paper" ? 26 : 22) * root.k; height: width
                radius: root.pack === "box" ? 24 * root.k : width / 2
                color: root.pack === "basket" ? "#ecd9bf" : Qt.lighter(root.packColor, 1.12)
                opacity: 0.9
            }
        }

        Repeater {
            model: root.spec.dots || []
            delegate: Item {
                id: dot
                required property var modelData
                required property int index
                x: (modelData.x - modelData.r) * root.k
                y: (modelData.y - modelData.r) * root.k
                width: 2 * modelData.r * root.k
                height: width
                // новый цветок «выскакивает» на своё место
                NumberAnimation { id: pop; target: dot; property: "scale"; from: 0; to: 1; duration: 420; easing.type: Easing.OutBack }
                Component.onCompleted: if (index >= root.shownDots) pop.start()
                // бутон выпуклый: под точкой — тёмный бок, он виден со стороны наклона
                Rectangle {
                    visible: !dot.modelData.green
                    width: parent.width; height: parent.height; radius: width / 2
                    x: -root.dragY * 0.06 * root.k - 0.5 * root.sway * root.k
                    y: (2.6 + root.dragX * 0.06) * root.k
                    color: Qt.darker(dot.modelData.color, 1.45)
                }

                // зелень — листок, направленный от центра букета
                Rectangle {
                    visible: dot.modelData.green
                    anchors.centerIn: parent
                    width: parent.width * 1.5; height: parent.height * 0.8
                    radius: height / 2
                    rotation: Math.atan2(dot.modelData.y - 100, dot.modelData.x - 100) * 180 / Math.PI
                    color: dot.modelData.color
                    border.color: Qt.darker(dot.modelData.color, 1.25); border.width: 1
                }
                // цветок — круглая точка с бликом
                Rectangle {
                    visible: !dot.modelData.green
                    anchors.fill: parent
                    radius: width / 2
                    color: dot.modelData.color
                    border.color: Qt.darker(dot.modelData.color, 1.3); border.width: Math.max(1, 1.4 * root.k)
                    Rectangle {
                        x: parent.width * 0.22; y: parent.height * 0.18
                        width: parent.width * 0.3; height: width; radius: width / 2
                        color: "white"; opacity: 0.35
                    }
                }
            }
        }
    }
}
