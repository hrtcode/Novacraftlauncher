import QtQuick

// 纯 Rectangle 模拟的 DropShadow，不依赖 Qt5Compat.GraphicalEffects。
// 效果是硬阴影（没有 GPU 模糊），但能跑。
// 用法：把 Shadow 放在被加阴影的 item 的同父级下面，anchors.fill 父的兄弟 item
Rectangle {
    id: root
    property int  horizontalOffset: 0
    property int  verticalOffset: 2
    property int  shadowRadius: 8
    property real shadowOpacity: 0.15
    property color shadowColor: "#000000"
    property int  spread: 4
    property Item target: null

    visible: target !== null
    color: root.shadowColor
    opacity: root.shadowOpacity
    radius: (target ? Math.max(0, target.radius - 2) : 6) + root.spread / 2

    function bind(t) {
        target = t;
        if (!t) return;
        x = t.x - root.spread + root.horizontalOffset;
        y = t.y - root.spread + root.verticalOffset;
        width = t.width + root.spread * 2;
        height = t.height + root.spread * 2;
    }
}
