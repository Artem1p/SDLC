import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

// Связь с сервером магазина: состояние, адрес, поиск в сети
SubPage {
    id: root
    required property Shop shop
    readonly property ApiClient api: shop.api

    title: "Сервер магазина"

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            x: Theme.gap
            width: parent.width - 2 * Theme.gap
            spacing: 12

            Card {
                Layout.fillWidth: true
                implicitHeight: 86
                selected: root.api.online
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 14
                    Rectangle { width: 14; height: 14; radius: 7; color: root.api.online ? Theme.ok : root.api.searching ? Theme.pink : Theme.warn }
                    Column {
                        Layout.fillWidth: true
                        Text { text: root.api.online ? "Подключено" : root.api.searching ? "Ищем сервер в сети…" : "Нет связи"; color: Theme.ink; font.pixelSize: 17; font.bold: true }
                        Text { width: parent.width; elide: Text.ElideRight; color: Theme.muted; font.pixelSize: 12
                               text: root.api.online ? root.api.serverUrl + (root.api.telegram ? " · Telegram-бот работает" : " · бот не настроен")
                                                     : "приложение работает на встроенных данных" }
                    }
                }
            }

            Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: Theme.ink; font.pixelSize: 13
                   text: "Через сервер приходят каталог и цены, статусы заказов от флориста, ответы в чате, общие отзывы и коды входа в Telegram. Запустите на компьютере программу «FlowerBox Сервер» — телефон должен быть в той же Wi-Fi сети." }

            PrimaryButton {
                Layout.fillWidth: true
                enabled: !root.api.searching
                text: root.api.searching ? "Ищем…" : "🔍  Найти сервер в сети"
                onClicked: root.api.discover()
            }

            Field {
                id: url
                Layout.topMargin: 6
                label: "Или введите адрес вручную (он показан в окне сервера)"
                placeholder: "http://192.168.1.10:8080"
                text: root.api.serverUrl
                inputHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                maximumLength: 100
                error: Validator.serverUrl(text)
                property bool tried: false
                showErrors: tried
            }
            PrimaryButton {
                Layout.fillWidth: true
                secondary: true
                text: "Подключиться"
                onClicked: {
                    url.tried = true
                    if (!url.valid)
                        return
                    root.api.serverUrl = url.text
                    root.api.reconnect()
                }
            }
        }
    }
}
