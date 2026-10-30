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

    // Общий конструктор: вкладка «Собрать» и будущая корзина работают с одним букетом
    BouquetBuilder { id: bouquetBuilder }

    // пример букета для демонстрации (ключ --demo)
    function fillDemo() {
        const f = bouquetBuilder.flowers
        for (let i = 0; i < 7; ++i) f.change(0, 1)   // розы
        for (let i = 0; i < 5; ++i) f.change(3, 1)   // пионы
        for (let i = 0; i < 2; ++i) f.change(7, 1)   // эвкалипт
        bouquetBuilder.next()                        // расположение
        bouquetBuilder.next()                        // упаковка
        carousel.currentIndex = 2
    }

    StackLayout {
        id: pages
        anchors.fill: parent
        anchors.bottomMargin: 96
        currentIndex: carousel.currentIndex

        HomePage { onOpenTab: (i) => carousel.currentIndex = i }
        CatalogPage { }
        BuilderPage { builder: bouquetBuilder }
        CartPage { }
        ProfilePage { }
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
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            anchors.margins: 14
            anchors.bottomMargin: 18
        }
    }
}
