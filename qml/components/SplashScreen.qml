import QtQuick
import FlowerBox

// Заставка при запуске: из бутона распускается роза — лепестки раскрываются в объёме,
// сверху падают лепестки, по буквам появляется название. Всё движение задаётся одним числом t (0…1),
// поэтому заставку можно остановить на любом кадре (ключ --splash).
Rectangle {
    id: splash
    property real t: 0
    property real frozenAt: -1            // 0…1 — показать этот кадр и не двигаться
    readonly property int duration: 2900  // мс
    readonly property string title: "FlowerBox"
    signal finished()

    // доля пути между моментами from и to (в мс) с плавным торможением
    function part(from, to) {
        const x = Math.max(0, Math.min(1, (t * duration - from) / (to - from)))
        return 1 - Math.pow(1 - x, 3)
    }
    // то же, но с лёгким «перелётом» в конце — живое раскрытие
    function spring(from, to) {
        const x = Math.max(0, Math.min(1, (t * duration - from) / (to - from)))
        const c = 1.70158
        return 1 + (c + 1) * Math.pow(x - 1, 3) + c * Math.pow(x - 1, 2)
    }

    z: 1000
    opacity: 1 - part(2500, 2900)
    scale: 1 + 0.08 * part(2500, 2900)
    gradient: Gradient {
        GradientStop { position: 0; color: "#fff7f9" }
        GradientStop { position: 1; color: "#ffd9e4" }
    }

    NumberAnimation on t {
        running: splash.visible && splash.frozenAt < 0
        from: 0; to: 1
        duration: splash.duration
        onFinished: splash.finished()
    }
    onFrozenAtChanged: if (frozenAt >= 0) t = frozenAt
    // пока идёт заставка, нажатия не проходят к экрану под ней
    MouseArea { anchors.fill: parent }

    // падающие лепестки
    Repeater {
        model: 16
        delegate: Rectangle {
            required property int index
            readonly property real phase: (index * 0.37) % 1
            readonly property real fall: (splash.t * 0.85 + phase) % 1
            width: 14 + (index * 7) % 10
            height: width * 0.62
            radius: height / 2
            x: ((index * 73) % 100) / 100 * splash.width + Math.sin(fall * 6.28 + index) * 22
            y: -30 + fall * (splash.height + 60)
            rotation: fall * 420 + index * 40
            color: ["#f4a6c0", "#ee8fb3", "#f9c4d6", "#e8799f"][index % 4]
            opacity: 0.55 * Math.min(1, splash.part(0, 500)) * (1 - Math.abs(fall - 0.5) * 0.6)
            transform: Rotation { origin.x: width / 2; origin.y: height / 2; axis { x: 1; y: 0; z: 0 } angle: fall * 540 }
        }
    }

    // роза: три кольца лепестков, внешние раскрываются первыми
    Item {
        id: rose
        readonly property var rings: [
            { n: 8, len: 104, wide: 74, from: 150, tilt: 18, color1: "#d9507f", color2: "#b8406f" },
            { n: 7, len: 80, wide: 60, from: 450, tilt: 34, color1: "#ea7aa2", color2: "#cf5585" },
            { n: 5, len: 56, wide: 46, from: 750, tilt: 52, color1: "#f6a9c3", color2: "#e2779f" }
        ]
        width: 240; height: 240
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.40 - height / 2
        scale: 0.6 + 0.4 * splash.spring(0, 900)
        rotation: -40 + 40 * splash.part(0, 1500)

        Repeater {
            model: rose.rings
            delegate: Item {
                id: ring
                required property var modelData
                required property int index
                readonly property real open: splash.spring(modelData.from, modelData.from + 900)
                anchors.fill: parent
                Repeater {
                    model: ring.modelData.n
                    delegate: Rectangle {
                        required property int index
                        width: ring.modelData.wide
                        height: ring.modelData.len
                        x: rose.width / 2 - width / 2
                        y: rose.height / 2 - height
                        radius: width / 2
                        gradient: Gradient {
                            GradientStop { position: 0; color: ring.modelData.color1 }
                            GradientStop { position: 1; color: ring.modelData.color2 }
                        }
                        border.color: "#33ffffff"; border.width: 1
                        opacity: Math.min(1, ring.open * 3)
                        // лепесток «поднимается» из бутона: наклон вокруг основания, затем поворот по кругу
                        transform: [
                            Scale { origin.x: width / 2; origin.y: height; xScale: 0.35 + 0.65 * ring.open; yScale: 0.2 + 0.8 * ring.open },
                            Rotation { origin.x: width / 2; origin.y: height; axis { x: 1; y: 0; z: 0 }
                                       angle: 86 - (86 - ring.modelData.tilt) * ring.open },
                            Rotation { origin.x: width / 2; origin.y: height
                                       angle: index * 360 / ring.modelData.n + ring.index * 23 }
                        ]
                    }
                }
            }
        }
        // сердцевина
        Rectangle {
            anchors.centerIn: parent
            width: 34 * splash.spring(900, 1500); height: width; radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0; color: "#ffd5e3" }
                GradientStop { position: 1; color: "#f08db0" }
            }
        }
    }

    // название по буквам
    Row {
        id: letters
        anchors.horizontalCenter: parent.horizontalCenter
        y: rose.y + rose.height + 26
        Repeater {
            model: splash.title.length
            delegate: Text {
                required property int index
                readonly property real show: splash.spring(1200 + index * 70, 1650 + index * 70)
                text: splash.title[index]
                color: Theme.brand
                font.pixelSize: 40; font.italic: true; font.bold: true
                opacity: Math.min(1, show * 1.5)
                transform: Translate { y: 26 * (1 - show) }
            }
        }
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: letters.y + letters.height + 6
        text: "цветы с доставкой"
        color: Theme.muted
        font.pixelSize: 15; font.letterSpacing: 2
        opacity: splash.part(1900, 2300)
    }
}
