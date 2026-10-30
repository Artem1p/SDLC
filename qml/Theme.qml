pragma Singleton
import QtQuick

// Нежный пастельный стиль FlowerBox — те же цвета, что в мокапах
QtObject {
    readonly property color page: "#fff7f9"
    readonly property color card: "#ffffff"
    readonly property color soft: "#ffe6ee"
    readonly property color soft2: "#ffd0dd"
    readonly property color pink: "#f4a6c0"
    readonly property color pinkLight: "#f08db1"
    readonly property color brand: "#b8406f"
    readonly property color ink: "#5b3445"
    readonly property color muted: "#a8798a"
    readonly property color line: "#f6dbe4"
    readonly property color ok: "#3f8a5f"
    readonly property color okSoft: "#e9f6ee"
    readonly property color warn: "#d0485b"
    readonly property color warnSoft: "#fdeaed"

    readonly property int radius: 22
    readonly property int gap: 18

    readonly property var packColors: [
        { name: "Пудровый", color: "#f6c1d1" }, { name: "Розовый", color: "#ee8fb3" },
        { name: "Белый", color: "#f7f2ef" }, { name: "Крафт", color: "#d7b291" },
        { name: "Лавандовый", color: "#c9b5e6" }, { name: "Мятный", color: "#b5dfcb" },
        { name: "Голубой", color: "#b9d4f0" }, { name: "Графит", color: "#4a3f44" }
    ]

    function plural(n, one, few, many) {
        const n10 = n % 10, n100 = n % 100
        if (n10 === 1 && n100 !== 11) return one
        if (n10 >= 2 && n10 <= 4 && (n100 < 10 || n100 >= 20)) return few
        return many
    }
}
