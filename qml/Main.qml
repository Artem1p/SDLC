import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import FlowerBox

ApplicationWindow {
    id: window
    width: 390
    height: 844
    visible: true
    title: "FlowerBox"
    color: Theme.page
    // системный шрифт платформы, чтобы латиница и кириллица выглядели одинаково
    font.family: Qt.platform.os === "windows" ? "Segoe UI" : "Roboto"

    // текущая вкладка; её можно задать и при запуске ключом --tab
    property alias tab: carousel.currentIndex

    // Общие для всех вкладок: конструктор букета и магазин (каталог, избранное, корзина, заказы)
    Shop {
        id: appShop
        // вход отозван на сервере — профиль снова гостевой
        onSessionExpired: UserData.loggedIn = false
    }
    // конструктор живёт в магазине: цветы и упаковки для него приходят с сервера
    readonly property BouquetBuilder bouquetBuilder: appShop.builder

    // пример для демонстрации (ключ --demo): букет из цветов флориста на шаге упаковки и он же в корзине
    function fillDemo() {
        const f = bouquetBuilder.flowers
        f.setCount(0, 7)
        f.setCount(1, 5)
        if (!bouquetBuilder.canGoNext)
            return
        bouquetBuilder.next()                        // расположение или упаковка
        if (bouquetBuilder.stepName !== "pack")
            bouquetBuilder.next()
        appShop.cart.addBouquet(bouquetBuilder)
        carousel.currentIndex = 2
    }

    // для показа и снимков: сразу вкладки, вошедший демо-пользователь
    // кадр заставки 0…1 для снимка (ключ --splash); -1 — заставка идёт как обычно
    property real splashFrame: -1

    function skipIntro() {
        splash.visible = false
        UserData.introDone = true
        UserData.loggedIn = true
        stack.clear(StackView.Immediate)
    }

    // ---------- экраны поверх вкладок ----------
    readonly property var pages: ({
        product: productPage, reviews: reviewsPage, tracking: trackingPage, notifications: notificationsPage,
        favorites: favoritesPage, occasion: occasionPage, addresses: addressesPage, payments: paymentsPage,
        settings: settingsPage, support: supportPage, edit: editPage, intro: introPage, login: loginPage,
        server: serverPage, about: aboutPage, policy: policyPage
    })
    // параметры по умолчанию, когда экран открывают ключом --page
    readonly property var pageDefaults: ({
        product: { productId: 0 }, reviews: { productId: 0 }, occasion: { occasion: "bday" },
        tracking: { orderNumber: appShop.orders.length ? appShop.orders[0].number : 0 }
    })

    function openPage(name, args) {
        const page = pages[name]
        if (!page)
            return
        const props = Object.assign({}, pageDefaults[name] || {}, args || {})
        // экран открыт ключом --page без номера букета — показываем первый букет каталога
        if ((name === "product" || name === "reviews") && !(args && args.productId !== undefined))
            props.productId = appShop.productOrFirst(-1).productId || 0
        // букет могли удалить в панели флориста, пока он был открыт в списке
        if ((name === "product" || name === "reviews") && !appShop.product(props.productId).name) {
            appShop.notify("Этот букет больше не продаётся")
            return
        }
        stack.push(page, props)
    }

    Component { id: productPage; ProductPage { shop: appShop } }
    Component { id: reviewsPage; ReviewsPage { shop: appShop } }
    Component { id: trackingPage; TrackingPage { shop: appShop } }
    Component { id: notificationsPage; NotificationsPage { shop: appShop } }
    Component { id: favoritesPage; FavoritesPage { shop: appShop } }
    Component { id: occasionPage; OccasionPage { shop: appShop } }
    Component { id: addressesPage; AddressesPage { } }
    Component { id: paymentsPage; PaymentsPage { } }
    Component { id: settingsPage; NotifySettingsPage { } }
    Component { id: supportPage; SupportPage { shop: appShop } }
    Component { id: editPage; ProfileEditPage { } }
    Component { id: serverPage; ServerPage { shop: appShop } }
    Component { id: aboutPage; AboutPage { shop: appShop } }
    Component { id: policyPage; PolicyPage { } }
    Component {
        id: introPage
        IntroPage {
            onFinished: {
                UserData.introDone = true
                stack.replace(null, loginPage)
            }
        }
    }
    Component { id: loginPage; LoginPage { shop: appShop; onFinished: stack.clear() } }

    Connections {
        target: Nav
        function onOpen(page, args) { window.openPage(page, args) }
        function onBack() { stack.depth > 1 ? stack.pop() : stack.clear(StackView.PopTransition) }
        function onTab(index) {
            stack.clear()
            carousel.currentIndex = index
        }
        function onFly(x, y, photo) { flyer.launch(x, y, photo) }
    }

    // Кнопка «назад» на Android закрывает верхний экран, а на вкладках выходит из приложения
    // только по второму нажатию за 2 секунды (на ПК крестик закрывает окно сразу)
    onClosing: (close) => {
        if (Qt.platform.os !== "android")
            return
        if (stack.depth > 0 && !(stack.currentItem instanceof IntroPage) && !(stack.currentItem instanceof LoginPage)) {
            close.accepted = false
            Nav.back()
        } else if (stack.depth === 0 && !exitTimer.running) {
            close.accepted = false
            toast.show("Нажмите «назад» ещё раз, чтобы выйти")
            exitTimer.start()
        }
    }
    Timer { id: exitTimer; interval: 2000 }

    Component.onCompleted: {
        if (!UserData.introDone)
            stack.push(introPage, {}, StackView.Immediate)
    }

    StackLayout {
        id: pagesLayout
        anchors.fill: parent
        anchors.bottomMargin: 96
        currentIndex: carousel.currentIndex
        // новая вкладка мягко проявляется и чуть поднимается
        onCurrentIndexChanged: tabIn.restart()
        transform: Translate { id: tabShift }
        ParallelAnimation {
            id: tabIn
            NumberAnimation { target: pagesLayout; property: "opacity"; from: 0; to: 1; duration: 220; easing.type: Easing.OutCubic }
            NumberAnimation { target: tabShift; property: "y"; from: 14; to: 0; duration: 260; easing.type: Easing.OutCubic }
        }

        HomePage { shop: appShop }
        CatalogPage { shop: appShop; onOpenTab: (i) => carousel.currentIndex = i }
        BuilderPage { builder: bouquetBuilder; shop: appShop; onOpenCart: carousel.currentIndex = 3 }
        CartPage { shop: appShop; onOpenTab: (i) => carousel.currentIndex = i }
        ProfilePage { id: profile; shop: appShop }
    }

    // Нижняя «живая» карусель поверх содержимого
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 112
        gradient: Gradient {
            GradientStop { position: 0; color: "#00fff7f9" }
            GradientStop { position: 0.35; color: Theme.page }
        }
        BottomCarousel {
            id: carousel
            badge: appShop.cart.count
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            anchors.margins: 14
            anchors.bottomMargin: 18
        }
    }

    // Экраны поверх вкладок закрывают и карусель
    StackView {
        id: stack
        anchors.fill: parent
        visible: depth > 0 || busy
        // экран выезжает справа, прежний чуть уходит в глубину; назад — в обратную сторону
        pushEnter: Transition {
            NumberAnimation { property: "x"; from: stack.width * 0.35; to: 0; duration: 280; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 220 }
        }
        pushExit: Transition {
            NumberAnimation { property: "scale"; from: 1; to: 0.94; duration: 280; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 220 }
        }
        popEnter: Transition {
            NumberAnimation { property: "scale"; from: 0.94; to: 1; duration: 260; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
        }
        popExit: Transition {
            NumberAnimation { property: "x"; from: 0; to: stack.width * 0.35; duration: 240; easing.type: Easing.InCubic }
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 220 }
        }
    }

    // Букет летит в корзину: кружок с фото по дуге от карточки к вкладке «Корзина»
    Rectangle {
        id: flyer
        property real t: 0
        property real fromX: 0
        property real fromY: 0
        property real toX: 0
        property real toY: 0
        property string photo: ""
        function launch(x, y, p) {
            const target = carousel.cartPoint()
            fromX = x; fromY = y; toX = target.x; toY = target.y; photo = p
            flight.restart()
        }
        visible: flight.running
        z: 90
        width: 64; height: 64; radius: 32
        // дуга: по прямой к корзине плюс подъём в середине пути
        x: fromX + (toX - fromX) * t - width / 2
        y: fromY + (toY - fromY) * t - 90 * Math.sin(t * Math.PI) - height / 2
        scale: 1 - 0.7 * t
        opacity: t < 0.85 ? 1 : (1 - t) / 0.15
        rotation: 200 * t
        color: Theme.pink
        border.color: "white"; border.width: 3
        RoundedPhoto { anchors.fill: parent; anchors.margins: 3; radius: width / 2; decodeWidth: 200; source: flyer.photo }
        Text { visible: !flyer.photo; anchors.centerIn: parent; text: "💐"; font.pixelSize: 28 }
        NumberAnimation { id: flight; target: flyer; property: "t"; from: 0; to: 1; duration: 620; easing.type: Easing.InOutCubic }
    }

    // Заставка при запуске
    SplashScreen {
        id: splash
        anchors.fill: parent
        frozenAt: window.splashFrame
        onFinished: visible = false
    }

    // Всплывающая подсказка сверху: новый статус заказа, ответ флориста
    Rectangle {
        id: toast
        property string text
        anchors.horizontalCenter: parent.horizontalCenter
        y: shown ? 14 : -height - 10
        property bool shown: false
        function show(t) {
            text = t
            shown = true
            toastTimer.restart()
        }
        width: Math.min(parent.width - 32, toastText.implicitWidth + 36)
        height: toastText.implicitHeight + 24
        radius: 18
        color: Theme.ink
        opacity: 0.95
        z: 100
        Behavior on y { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
        Text {
            id: toastText
            anchors.centerIn: parent
            width: Math.min(implicitWidth, window.width - 68)
            text: "💐  " + toast.text
            color: "white"; font.pixelSize: 14; font.bold: true
            wrapMode: Text.WordWrap
        }
        Timer { id: toastTimer; interval: 3500; onTriggered: toast.shown = false }
        TapHandler { onTapped: toast.shown = false }
        Connections {
            target: appShop
            function onNotify(text) {
                toast.show(text)
                UserData.notificationsRead = false
            }
        }
    }
}
