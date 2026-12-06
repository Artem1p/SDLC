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

    readonly property var monthShort: ["ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН", "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"]

    // «сегодня», «завтра», «через 3 дня» до ближайшей даты month/day (месяц с 1)
    function daysUntil(month, day) {
        const now = new Date()
        const today = new Date(now.getFullYear(), now.getMonth(), now.getDate())
        let next = new Date(now.getFullYear(), month - 1, day)
        if (next < today)
            next = new Date(now.getFullYear() + 1, month - 1, day)
        const n = Math.round((next - today) / 86400000)
        return n === 0 ? "сегодня" : n === 1 ? "завтра" : "через " + n + " " + plural(n, "день", "дня", "дней")
    }

    // 95 → «95 BYN», 85.5 → «85,50 BYN»
    function money(v) {
        const r = Math.round(v * 100) / 100
        return (Number.isInteger(r) ? String(r) : r.toFixed(2).replace(".", ",")) + " BYN"
    }

    function plural(n, one, few, many) {
        const n10 = n % 10, n100 = n % 100
        if (n10 === 1 && n100 !== 11) return one
        if (n10 >= 2 && n10 <= 4 && (n100 < 10 || n100 >= 20)) return few
        return many
    }
}
