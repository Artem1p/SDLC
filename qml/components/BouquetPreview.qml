import QtQuick
import QtQuick.Effects

// Картинка букета на квадратном холсте 200×200: задний слой упаковки, цветы в полный рост, передний слой с бантом.
// spec — BouquetBuilder.preview, картинка готового букета или её копия в корзине и заказе.
// Раскладку и адреса картинок считает C++ (fb::previewSpec): у каждого цветка — центр головки и наклон к точке связки.
// Тот же файл рисует букеты в панели флориста — поэтому пути к картинкам приходят в самом spec.
Item {
    id: root
    property var spec: ({})
    readonly property real unit: width / 200
    readonly property string pack: spec.pack || "paper"
    readonly property int colorIndex: spec.color || 0
    readonly property bool hasFlowers: (spec.layout || []).length > 0
    // старые сохранённые букеты (до своих цветов) путей не содержат — для них встроенные картинки приложения
    readonly property string packBase: spec.packBase || "qrc:/qt/qml/FlowerBox/resources/pack/"

    // настоящее фото букета (spec.photo) закрывает рисунок из цветов; photoRadius — скругление его углов
    readonly property string photo: spec.photo || ""
    readonly property bool photoShown: photo.length > 0 && photoImage.status === Image.Ready
    readonly property bool useMask: GraphicsInfo.api !== GraphicsInfo.Software && photoRadius > 0
    property real photoRadius: 0

    implicitWidth: 200
    implicitHeight: width

    Image {
        id: photoImage
        anchors.fill: parent
        visible: root.photoShown && !root.useMask
        clip: true
        source: root.photo
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        mipmap: true
        sourceSize.width: 900
        z: 1
    }
    Item {
        id: photoMask
        anchors.fill: parent
        visible: false
        layer.enabled: root.useMask
        Rectangle { anchors.fill: parent; radius: root.photoRadius }
    }
    MultiEffect {
        anchors.fill: parent
        visible: root.photoShown && root.useMask
        source: photoImage
        maskEnabled: true
        maskSource: photoMask
        z: 1
    }

    Image {
        anchors.fill: parent
        visible: root.hasFlowers && !root.photoShown
        mipmap: true
        source: root.packBase + root.pack + "_back_" + root.colorIndex
                + (root.pack === "paper" ? "_" + (root.spec.extraSheets || 0) : "") + ".png"
    }

    // Стебли ниже коробки и корзины не видны, из бумажного кулька они чуть выглядывают снизу
    Item {
        width: parent.width
        height: (root.pack === "paper" ? 200 : 184) * root.unit
        clip: true
        visible: !root.photoShown

        Repeater {
            model: root.spec.layout || []
            delegate: Image {
                required property var modelData
                // цветок целиком: холст 160×260 единиц, головка в точке (80, 45)
                width: 160 * root.unit
                height: 260 * root.unit
                x: (modelData.x - 80) * root.unit
                y: (modelData.y - 45) * root.unit
                mipmap: true
                asynchronous: true
                source: modelData.image || "qrc:/qt/qml/FlowerBox/resources/flowers/" + modelData.sprite + ".png"
                transform: [
                    Scale { origin.x: 80 * root.unit; origin.y: 45 * root.unit; xScale: modelData.scale; yScale: modelData.scale },
                    Rotation { origin.x: 80 * root.unit; origin.y: 45 * root.unit; angle: modelData.rotation }
                ]
            }
        }
    }

    Image {
        anchors.fill: parent
        visible: root.hasFlowers && !root.photoShown
        mipmap: true
        source: root.packBase + root.pack + "_front_" + root.colorIndex + ".png"
    }
}
