import QtQuick
import QtQuick.Controls
import NovaCraftLauncher

// BHL 浅色玻璃卡片：白色 rgba 0.55 + 1px 浅描边 + 软阴影
// - `title` / `subtitle` 自动渲染在顶部
// - 子元素默认放到 `contentItemImpl`（fill 整张卡），自己 anchors 即可
// - 也支持 page 用 `contentItem: SomeItem { ... }` 整体替换
Rectangle {
    id: root
    property int    cornerRadius: Theme.radius
    property bool   selected: false
    property string title: ""
    property string subtitle: ""
    property bool   interactive: false
    // tintOpacity 控制卡片白底覆盖度（BHL 浅色玻璃：默认 0.55 半透明白）
    property real   tintOpacity: 0.55
    signal clicked()

    color: selected ? Theme.accentSoft : Qt.rgba(1, 1, 1, tintOpacity)
    radius: cornerRadius
    border.width: selected ? 1.5 : 1
    border.color: selected ? Theme.accent : Theme.border
    antialiasing: true
    smooth: true

    layer.enabled: true
    layer.smooth: true
    layer.samples: 4

    Behavior on color   { ColorAnimation { duration: Theme.durFast } }
    Behavior on border.color { ColorAnimation { duration: Theme.durFast } }

    // Soft drop shadow behind the card (drawn larger and translated down).
    Rectangle {
        anchors.fill: parent
        anchors.margins: -8
        z: -1
        color: Qt.rgba(0, 0, 0, 0.18)
        radius: parent.radius + 8
        opacity: 0.38
        transform: Translate { y: 6 }
    }

    // Top glass highlight.
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 1
        anchors.leftMargin: parent.radius / 2
        anchors.rightMargin: parent.radius / 2
        height: 1
        color: Qt.rgba(1, 1, 1, 0.65)
        radius: 0.5
        opacity: 0.7
    }

    // 内容区：page 自己 anchors.fill: parent
    default property alias data: contentItemImpl.data

    Item {
        id: contentItemImpl
        anchors.fill: parent
        anchors.topMargin: (root.title !== "" || root.subtitle !== "") ? 56 : 0
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.bottomMargin: 16
        clip: true
    }

    // 标题（浮在顶部，绝对定位）
    Column {
        id: header
        visible: root.title !== "" || root.subtitle !== ""
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 16
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 2
        z: 10
        Text {
            visible: root.title !== ""
            text: root.title
            font.pixelSize: Theme.fontLg
            font.weight: Font.DemiBold
            color: root.selected ? Theme.accent : Theme.textPrimary
        }
        Text {
            visible: root.subtitle !== ""
            text: root.subtitle
            font.pixelSize: Theme.fontSm
            color: Theme.textSecondary
        }
    }

    // 鼠标光标：HoverHandler 不拦截 click，让子元素 (MacButton/Text) 自己接收
    HoverHandler {
        enabled: root.interactive
        cursorShape: Qt.PointingHandCursor
    }
    // 整卡点击：TapHandler 默认 propagateComposedEvents=true，不消费事件
    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: if (root.interactive) root.clicked()
    }
}
