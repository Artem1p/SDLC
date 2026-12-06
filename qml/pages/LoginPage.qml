import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Вход: по номеру и паролю, регистрация нового покупателя или вход по коду из Telegram.
// Все поля проверяются (Validator), ошибки сервера показываются под кнопкой.
Rectangle {
    id: root
    required property Shop shop
    signal finished()

    property string mode: "login"     // login, register, code
    property bool waiting: false
    property bool submitted: false
    property bool codeSent: false
    property string codeMode: ""      // link, sent, demo
    property string link: ""
    property string shownCode: ""

    readonly property string fullPhone: Validator.normalizedPhone(phone.text)
    readonly property bool formOk: phone.valid && (mode === "code"
                                   || (mode === "login" && password.text.length > 0)
                                   || (mode === "register" && name.valid && password.valid && repeat.valid))

    color: Theme.page

    function setMode(m) {
        mode = m
        submitted = false
        codeSent = false
        code.text = ""
        serverError.text = ""
    }

    function submit() {
        serverError.text = ""
        submitted = true
        if (!formOk)
            return
        waiting = true
        if (mode === "login")
            shop.loginWithPassword(fullPhone, password.text)
        else if (mode === "register")
            shop.registerUser(name.text.trim(), fullPhone, password.text)
        else
            shop.startLogin(fullPhone)
    }

    Connections {
        target: root.shop
        function onLoginCode(mode, link, codeText, err) {
            root.waiting = false
            if (err.length) {
                serverError.text = err
                return
            }
            root.codeMode = mode
            root.link = link
            root.shownCode = codeText
            root.codeSent = true
            if (mode === "link")
                Qt.openUrlExternally(link)
            code.input.forceActiveFocus()
        }
        function onLoginFinished(ok, phone_, name_, err) {
            root.waiting = false
            if (!ok) {
                serverError.text = err
                code.text = ""
                return
            }
            UserData.phone = phone_
            UserData.name = name_.length ? name_ : root.mode === "register" ? name.text.trim() : UserData.name
            UserData.loggedIn = true
            root.finished()
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 90
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 26; topMargin: 36 }
            spacing: 12

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 110; Layout.preferredHeight: 110
                fillMode: Image.PreserveAspectFit; mipmap: true
                source: "qrc:/qt/qml/FlowerBox/resources/images/logo.png"
            }
            Text { Layout.alignment: Qt.AlignHCenter; text: "FlowerBox"; color: Theme.brand; font.pixelSize: 32; font.italic: true; font.bold: true }

            // Вход / Регистрация
            Rectangle {
                visible: root.mode !== "code"
                Layout.fillWidth: true
                Layout.topMargin: 6
                height: 46; radius: 16; color: Theme.soft
                Row {
                    anchors.fill: parent
                    anchors.margins: 4
                    Repeater {
                        model: [ { id: "login", t: "Вход" }, { id: "register", t: "Регистрация" } ]
                        delegate: Rectangle {
                            required property var modelData
                            width: parent.width / 2; height: parent.height; radius: 12
                            color: root.mode === modelData.id ? "white" : "transparent"
                            Text { anchors.centerIn: parent; text: modelData.t; font.pixelSize: 14; font.bold: true
                                   color: root.mode === modelData.id ? Theme.brand : Theme.muted }
                            TapHandler { onTapped: root.setMode(modelData.id) }
                        }
                    }
                }
            }
            Text {
                visible: root.mode === "code"
                Layout.topMargin: 6
                text: root.codeSent ? "Введите код" : "Вход по коду из Telegram"
                color: Theme.ink; font.pixelSize: 22; font.bold: true
            }
            Text {
                visible: root.mode === "code"
                Layout.fillWidth: true; wrapMode: Text.WordWrap
                color: Theme.muted; font.pixelSize: 14
                text: !root.codeSent ? "Пришлём код в Telegram-бот магазина."
                    : root.codeMode === "link" ? "Откройте бота FlowerBox и нажмите «Start» — код придёт сообщением."
                    : root.codeMode === "sent" ? "Код отправлен вам в Telegram."
                    : "Бот магазина пока не подключён. Ваш код: " + root.shownCode
            }

            Field {
                id: name
                visible: root.mode === "register"
                label: "Имя"
                placeholder: "Как к вам обращаться"
                maximumLength: 40
                error: Validator.name(text)
                showErrors: root.submitted
                onAccepted: root.submit()
            }
            Field {
                id: phone
                visible: !(root.mode === "code" && root.codeSent)
                label: "Телефон"
                placeholder: "+375 29 123-45-67"
                inputHints: Qt.ImhDialableCharactersOnly
                maximumLength: 20
                error: Validator.phone(text)
                showErrors: root.submitted
                onEdited: serverError.text = ""
                onAccepted: root.submit()
            }
            Field {
                id: password
                visible: root.mode !== "code"
                label: "Пароль"
                placeholder: root.mode === "register" ? "Не короче 6 символов, буквы и цифры" : "Пароль"
                echoMode: show.checked ? TextInput.Normal : TextInput.Password
                maximumLength: 64
                // при входе неверный пароль скажет сервер; при регистрации проверяем правила сразу
                error: root.mode === "register" ? Validator.password(text) : text.length ? "" : "Введите пароль"
                showErrors: root.submitted
                onEdited: serverError.text = ""
                onAccepted: root.submit()
            }
            Field {
                id: repeat
                visible: root.mode === "register"
                label: "Повторите пароль"
                echoMode: show.checked ? TextInput.Normal : TextInput.Password
                maximumLength: 64
                error: Validator.passwordRepeat(password.text, text)
                showErrors: root.submitted
                onAccepted: root.submit()
            }
            CheckBox {
                id: show
                visible: root.mode !== "code"
                leftPadding: 0
                text: "Показать пароль"
                contentItem: Text { leftPadding: show.indicator.width + 8; text: show.text; color: Theme.ink; font.pixelSize: 13; verticalAlignment: Text.AlignVCenter }
                indicator: Rectangle {
                    y: (show.height - height) / 2
                    width: 22; height: 22; radius: 7
                    color: show.checked ? Theme.brand : Theme.card
                    border.color: show.checked ? Theme.brand : Theme.soft2; border.width: 1.5
                    Text { anchors.centerIn: parent; visible: show.checked; text: "✓"; color: "white"; font.pixelSize: 13; font.bold: true }
                }
            }

            Field {
                id: code
                visible: root.mode === "code" && root.codeSent
                label: "Код"
                placeholder: "4 цифры"
                inputHints: Qt.ImhDigitsOnly
                maximumLength: 4
                error: Validator.code(text)
                onEdited: {
                    serverError.text = ""
                    if (valid && !root.waiting) {
                        root.waiting = true
                        root.shop.verifyLogin(root.fullPhone, text)
                    }
                }
            }

            Text { id: serverError; visible: text.length > 0; Layout.fillWidth: true; wrapMode: Text.WordWrap; color: Theme.warn; font.pixelSize: 13; font.bold: true }

            PrimaryButton {
                visible: !(root.mode === "code" && root.codeSent)
                Layout.fillWidth: true
                Layout.topMargin: 4
                implicitHeight: 54
                enabled: !root.waiting
                text: root.waiting ? "Подождите…" : root.mode === "login" ? "Войти" : root.mode === "register" ? "Зарегистрироваться" : "Получить код"
                onClicked: root.submit()
            }
            PrimaryButton {
                visible: root.mode === "code" && root.codeSent && root.codeMode === "link"
                Layout.fillWidth: true
                secondary: true
                text: "✈  Открыть Telegram"
                onClicked: Qt.openUrlExternally(root.link)
            }
            Text {
                visible: root.mode === "code" && root.codeSent
                text: "Изменить номер"; color: Theme.brand; font.pixelSize: 14; font.bold: true
                TapHandler { onTapped: { root.codeSent = false; code.text = "" } }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 6
                // вход по коду есть, только когда у магазина подключён Telegram-бот
                visible: root.mode === "code" || root.shop.api.telegram
                text: root.mode === "code" ? "‹ Вход по паролю" : "Войти по коду из Telegram"
                color: Theme.brand; font.pixelSize: 14; font.bold: true
                TapHandler { onTapped: root.setMode(root.mode === "code" ? "login" : "code") }
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Продолжить без входа"; color: Theme.muted; font.pixelSize: 14; font.bold: true
                TapHandler { onTapped: root.finished() }
            }
        }
    }

    Text {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 22 }
        horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
        textFormat: Text.StyledText
        linkColor: Theme.brand
        text: "Продолжая, вы соглашаетесь с <a href='policy'>условиями и политикой конфиденциальности</a>"
        color: Theme.muted; font.pixelSize: 11
        onLinkActivated: Nav.open("policy", {})
    }
}
