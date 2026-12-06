import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Поле ввода с подписью и проверкой. error — текст ошибки из Validator (пустой — всё верно).
// Ошибка видна, когда человек ушёл из поля, или после попытки отправить форму (showErrors).
ColumnLayout {
    id: field
    property alias label: caption.text
    property alias text: input.text
    property alias placeholder: input.placeholderText
    property alias inputHints: input.inputMethodHints
    property alias validator: input.validator
    property alias maximumLength: input.maximumLength
    property alias echoMode: input.echoMode
    property alias input: input
    property string error: ""
    property bool showErrors: false
    property bool touched: false
    readonly property bool valid: error.length === 0
    readonly property bool errorShown: !valid && (touched || showErrors)
    signal edited()
    signal accepted()

    Layout.fillWidth: true
    spacing: 5

    Text { id: caption; visible: text.length > 0; color: Theme.muted; font.pixelSize: 12; font.bold: true }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 46
        radius: 14
        color: field.errorShown ? "#fff6f7" : Theme.card
        border.color: field.errorShown ? Theme.warn : input.activeFocus ? Theme.pink : Theme.line
        border.width: 1.5
        TextField {
            id: input
            anchors.fill: parent
            leftPadding: 14
            placeholderTextColor: "#c9a9b5"
            color: Theme.ink
            font.pixelSize: 15
            background: null
            onTextEdited: field.edited()
            onAccepted: field.accepted()
            // поле проверяется, когда из него уходят
            onActiveFocusChanged: if (!activeFocus && text.length > 0) field.touched = true
        }
    }
    Text {
        visible: field.errorShown
        Layout.fillWidth: true
        text: "⚠ " + field.error
        color: Theme.warn
        font.pixelSize: 12; font.bold: true
        wrapMode: Text.WordWrap
    }
}
