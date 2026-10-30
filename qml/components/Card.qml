import QtQuick
import FlowerBox

// Белая скруглённая карточка; при selected — розовая рамка как у выбранного варианта
Rectangle {
    property bool selected: false
    radius: Theme.radius
    color: selected ? Theme.soft : Theme.card
    border.width: 2
    border.color: selected ? Theme.brand : Theme.line
    Behavior on color { ColorAnimation { duration: 150 } }
}
