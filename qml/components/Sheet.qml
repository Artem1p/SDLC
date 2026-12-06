import QtQuick
import QtQuick.Controls
import FlowerBox

// Шторка снизу экрана поверх вкладок: фильтры каталога, оформление заказа
Popup {
    id: sheet
    parent: Overlay.overlay
    width: parent ? parent.width : 0
    height: Math.min(implicitHeight, parent ? parent.height * 0.92 : 0)
    // анимируется не y, а доля выезда: привязка y остаётся живой, поэтому шторка открывается
    // каждый раз и сама подстраивается, когда меняется её высота (например, «Заказ принят»)
    property real shown: 0
    y: parent ? parent.height - height * shown : 0
    modal: true
    padding: Theme.gap
    topPadding: 30

    Overlay.modal: Rectangle { color: "#665b3445" }

    background: Rectangle {
        radius: 28
        color: Theme.page
        // нижние углы прямые — шторка прилегает к краю экрана
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 28; color: Theme.page }
        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; y: 10; width: 44; height: 5; radius: 3; color: Theme.soft2 }
    }

    enter: Transition { NumberAnimation { property: "shown"; from: 0; to: 1; duration: 220; easing.type: Easing.OutCubic } }
    exit: Transition { NumberAnimation { property: "shown"; to: 0; duration: 180; easing.type: Easing.InCubic } }
}
