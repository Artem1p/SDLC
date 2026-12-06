pragma Singleton
import QtQuick
import QtCore

// Данные пользователя, которые хранятся на телефоне: профиль, адреса, важные даты, настройки уведомлений.
// Списки хранятся строкой JSON — так их надёжно сохраняет Settings.
QtObject {
    id: root

    // вход и первый запуск
    property bool introDone: false
    property bool loggedIn: false

    // профиль
    property string name: ""
    property string phone: ""
    property string email: ""
    property string birthday: ""
    readonly property string displayName: loggedIn ? (name.length ? name : phone) : "Гость"

    readonly property var flowers: JSON.parse(store.flowersJson)          // любимые цветы
    readonly property var addresses: JSON.parse(store.addressesJson)
    readonly property var dates: JSON.parse(store.datesJson)              // важные даты
    readonly property var notify: JSON.parse(store.notifyJson)            // настройки уведомлений
    property int defaultAddress: 0
    // способ оплаты при получении: 0 — картой, 1 — наличными
    property int payment: 0
    readonly property var paymentNames: ["Картой при получении", "Наличными при получении"]
    property bool notificationsRead: true

    // текущее время для таймеров заказа; обновляется каждые 20 секунд
    property real now: Date.now()

    function setFlowers(list) { store.flowersJson = JSON.stringify(list) }
    function setAddresses(list) { store.addressesJson = JSON.stringify(list) }
    function setDates(list) { store.datesJson = JSON.stringify(list) }
    function setNotify(key, value) {
        const n = Object.assign({}, notify)
        n[key] = value
        store.notifyJson = JSON.stringify(n)
    }

    // выйти и стереть личные данные с телефона (после удаления аккаунта или выхода)
    function forget() {
        loggedIn = false
        name = ""
        phone = ""
        email = ""
        birthday = ""
        setAddresses([])
        setDates([])
    }

    // Этап заказа: 0 принят, 1 собран, 2 в пути, 3 вручён — его ставит флорист в панели сервера; 4 — отменён
    readonly property int cancelled: 4
    function orderStage(order) {
        return order.remote ? order.status : 3
    }
    // заказ ещё выполняется: не вручён и не отменён
    function orderActive(order) {
        return orderStage(order) < 3
    }
    function minutesLeft(order) {
        return Math.max(1, order.minutesLeft || 1)
    }
    // доля пути курьера для карты отслеживания; время в пути задаёт магазин
    function routeProgress(order) {
        return Math.max(0, 1 - minutesLeft(order) / (order.deliveryMinutes || 25))
    }
    readonly property var stageNames: ["Принят", "Собран", "В пути", "Вручён"]

    property Timer clock: Timer {
        interval: 20000; running: true; repeat: true
        onTriggered: root.now = Date.now()
    }

    property Settings store: Settings {
        category: "user"
        property alias introDone: root.introDone
        property alias loggedIn: root.loggedIn
        property alias name: root.name
        property alias phone: root.phone
        property alias email: root.email
        property alias birthday: root.birthday
        property alias defaultAddress: root.defaultAddress
        property alias payment: root.payment
        property alias notificationsRead: root.notificationsRead
        property int dataVersion: 0
        property string flowersJson: '[]'
        property string addressesJson: '[]'
        property string datesJson: '[]'
        property string notifyJson: JSON.stringify({
            delivery: true, photo: true, rate: false, dates: true, before: 1, at: 1,
            promo: true, bonus: true, price: false, channel: 0
        })

        // данные из демонстрационной версии (выдуманные адреса, даты, «Анна») убираем один раз
        Component.onCompleted: {
            if (dataVersion >= 2)
                return
            if (addressesJson.indexOf("ул. Цветочная, 12") >= 0)
                addressesJson = "[]"
            if (datesJson.indexOf("Бабушка") >= 0)
                datesJson = "[]"
            if (root.name === "Анна" && !root.loggedIn)
                root.name = ""
            if (root.payment > 1)
                root.payment = 0
            dataVersion = 2
        }
    }
}
