import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Редактирование профиля: имя, телефон, e-mail, день рождения, любимые цветы. Все поля проверяются.
SubPage {
    id: root
    title: "Мой профиль"
    property var flowers: UserData.flowers.slice()
    property bool submitted: false
    readonly property bool formOk: nameField.valid && phoneField.valid && emailField.valid && birthdayField.valid

    readonly property var allFlowers: [
        { id: "peony", t: "🌸 Пионы" }, { id: "rose", t: "🌹 Розы" }, { id: "tulip", t: "🌷 Тюльпаны" },
        { id: "gerbera", t: "🌼 Герберы" }, { id: "lily", t: "🧡 Лилии" }, { id: "sunflower", t: "🌻 Подсолнухи" }
    ]

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: column.implicitHeight + 24
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: column
                x: Theme.gap
                width: parent.width - 2 * Theme.gap
                spacing: 12

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 96; height: 96; radius: 48
                    border.color: "white"; border.width: 4
                    gradient: Gradient {
                        GradientStop { position: 0; color: Theme.pink }
                        GradientStop { position: 1; color: Theme.pinkLight }
                    }
                    Text { anchors.centerIn: parent; text: (nameField.text.trim()[0] || "?").toUpperCase(); color: "white"; font.pixelSize: 40; font.bold: true }
                }

                Field {
                    id: nameField
                    label: "Имя"
                    text: UserData.name
                    placeholder: "Как к вам обращаться"
                    maximumLength: 40
                    error: Validator.name(text)
                    showErrors: root.submitted
                }
                Field {
                    id: phoneField
                    label: "Телефон"
                    text: UserData.phone
                    placeholder: "+375 29 123-45-67"
                    inputHints: Qt.ImhDialableCharactersOnly
                    maximumLength: 20
                    error: text.length ? Validator.phone(text) : ""
                    showErrors: root.submitted
                }
                Field {
                    id: emailField
                    label: "E-mail"
                    text: UserData.email
                    placeholder: "для чеков и писем"
                    inputHints: Qt.ImhEmailCharactersOnly
                    maximumLength: 80
                    error: Validator.email(text)
                    showErrors: root.submitted
                }
                Field {
                    id: birthdayField
                    label: "Мой день рождения"
                    text: UserData.birthday
                    placeholder: "ДД.ММ.ГГГГ"
                    inputHints: Qt.ImhPreferNumbers
                    maximumLength: 10
                    error: Validator.birthday(text)
                    showErrors: root.submitted
                }

                Text { Layout.topMargin: 6; text: "ЛЮБИМЫЕ ЦВЕТЫ"; color: Theme.muted; font.pixelSize: 12; font.bold: true }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: root.allFlowers
                        delegate: Chip {
                            required property var modelData
                            text: modelData.t
                            selected: root.flowers.indexOf(modelData.id) >= 0
                            onClicked: {
                                const list = root.flowers.slice()
                                const i = list.indexOf(modelData.id)
                                if (i >= 0) list.splice(i, 1); else list.push(modelData.id)
                                root.flowers = list
                            }
                        }
                    }
                }
            }
        }

        Text {
            visible: root.submitted && !root.formOk
            Layout.fillWidth: true
            Layout.leftMargin: Theme.gap
            text: "Проверьте поля, отмеченные красным"
            color: Theme.warn; font.pixelSize: 13; font.bold: true
        }
        PrimaryButton {
            Layout.fillWidth: true
            Layout.margins: Theme.gap
            Layout.bottomMargin: 18
            text: "Сохранить"
            onClicked: {
                root.submitted = true
                if (!root.formOk)
                    return
                UserData.name = nameField.text.trim()
                UserData.phone = phoneField.text.length ? Validator.normalizedPhone(phoneField.text) : ""
                UserData.email = emailField.text.trim()
                UserData.birthday = birthdayField.text.trim()
                UserData.setFlowers(root.flowers)
                Nav.back()
            }
        }
    }
}
