pragma Singleton
import QtQuick

// Переходы между экранами. Любая страница зовёт Nav.open("product", { productId: 3 }),
// Main.qml кладёт экран в стек поверх вкладок или переключает вкладку.
QtObject {
    signal open(string page, var args)
    signal back()
    signal tab(int index)
    // букет «улетает» в корзину из точки (x, y) окна; photo — его фото или пусто
    signal fly(real x, real y, string photo)
}
