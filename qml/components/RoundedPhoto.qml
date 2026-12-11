import QtQuick
import QtQuick.Effects

// Фото со скруглёнными углами: заполняет рамку целиком, лишнее по краям обрезается
Item {
    id: root
    property string source
    property real radius: 0
    property int decodeWidth: 1000   // до какой ширины уменьшать при загрузке — экономит память
    property real zoom: 1            // 1 — фото целиком, больше — крупный план середины
    readonly property bool ready: source.length > 0 && image.status === Image.Ready
    readonly property bool useMask: GraphicsInfo.api !== GraphicsInfo.Software && radius > 0

    Item {
        id: frame
        anchors.fill: parent
        visible: root.ready && !root.useMask
        clip: true
        Image {
            id: image
            anchors.centerIn: parent
            width: parent.width * root.zoom
            height: parent.height * root.zoom
            source: root.source
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            mipmap: true
            sourceSize.width: root.decodeWidth
        }
    }
    Item {
        id: mask
        anchors.fill: parent
        visible: false
        layer.enabled: root.useMask
        Rectangle { anchors.fill: parent; radius: root.radius }
    }
    MultiEffect {
        anchors.fill: parent
        visible: root.ready && root.useMask
        source: frame
        maskEnabled: true
        maskSource: mask
    }
}
