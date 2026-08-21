import QtQuick
import NovaCraftLauncher

// A glassy, raised macOS-style card.
Rectangle {
    id: root
    property int   cornerRadius: Theme.radiusLg
    property int   padding: Theme.spacingLg
    property color background: Theme.surfaceRaised
    property bool  interactive: false
    property bool  selected: false
    property bool  sunken: false
    property alias pressed: area.pressed
    signal clicked()

    color: sunken
            ? Theme.surfaceSunken
            : (interactive && area.pressed
                ? Theme.pressed
                : (interactive && area.containsMouse
                    ? Qt.lighter(background, 1.01)
                    : background))
    radius: cornerRadius
    border.width: selected ? 2 : 1
    border.color: selected ? Theme.accent : Theme.border

    Behavior on color {
        ColorAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic }
    }

    // 简化阴影：单层偏移矩形
    Rectangle {
        anchors.fill: parent
        anchors.topMargin: 2
        anchors.bottomMargin: -2
        radius: parent.cornerRadius
        color: "black"
        opacity: 0.06
        z: -1
    }

    // Subtle highlight along the top edge
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        radius: 1
        color: Qt.rgba(1, 1, 1, 0.6)
        visible: !root.sunken
    }

    MouseArea {
        id: area
        anchors.fill: parent
        enabled: root.interactive
        hoverEnabled: root.interactive
        cursorShape: root.interactive ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
