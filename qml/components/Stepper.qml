import QtQuick
import QtQuick.Controls
import FlowerBox

// Счётчик «− N +»; с editable число можно ввести с клавиатуры
Rectangle {
    id: root
    property int value: 0
    property int minimum: 0
    property int maximum: 99
    property bool editable: false
    signal decrement()
    signal increment()
    signal edited(int value)   // введено с клавиатуры, уже в пределах minimum…maximum

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 38
    radius: 14
    color: Theme.soft
    border.color: input.activeFocus ? Theme.brand : "transparent"
    border.width: 1.5

    component StepButton: AbstractButton {
        property string sign
        width: 32; height: 32
        opacity: enabled ? 1 : 0.35
        background: Rectangle { radius: 11; color: "white" }
        contentItem: Text {
            text: parent.sign
            color: Theme.brand
            font.pixelSize: 18; font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    function commit() {
        const n = parseInt(input.text)
        const v = isNaN(n) ? root.minimum : Math.max(root.minimum, Math.min(root.maximum, n))
        input.text = v
        if (v !== root.value)
            root.edited(v)
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 4
        StepButton { sign: "−"; enabled: root.value > root.minimum; onClicked: { input.focus = false; root.decrement() } }
        TextInput {
            id: input
            width: root.editable ? 34 : 26; height: 32
            readOnly: !root.editable
            activeFocusOnPress: root.editable
            color: Theme.ink
            font.pixelSize: 15; font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            inputMethodHints: Qt.ImhDigitsOnly
            maximumLength: String(root.maximum).length
            validator: IntValidator { bottom: 0; top: root.maximum }
            selectByMouse: false
            // пока поле не в фокусе, показываем значение модели
            onActiveFocusChanged: if (activeFocus) selectAll(); else root.commit()
            onTextEdited: { const n = parseInt(text); if (!isNaN(n) && n >= root.minimum && n <= root.maximum && n !== root.value) root.edited(n) }
            onAccepted: { root.commit(); focus = false }
            Binding on text { value: String(root.value); when: !input.activeFocus }
        }
        StepButton { sign: "+"; enabled: root.value < root.maximum; onClicked: { input.focus = false; root.increment() } }
    }
}
