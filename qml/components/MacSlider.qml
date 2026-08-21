import QtQuick
import NovaCraftLauncher

// macOS-style slider with smooth value transitions.
Item {
    id: root
    property real from: 0
    property real to: 1
    property real value: 0.5
    property bool enabled: true
    property int  trackHeight: 4
    signal moved(real value)

    implicitHeight: 22
    implicitWidth: 160

    readonly property real _norm: (value - from) / Math.max(0.0001, to - from)

    Rectangle {
        id: track
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: root.trackHeight
        radius: height / 2
        color: Theme.surfaceSunken
    }

    Rectangle {
        anchors.left: track.left
        anchors.top: track.top
        anchors.bottom: track.bottom
        width: track.width * root._norm
        radius: height / 2
        color: Theme.accent
        Behavior on width { NumberAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic } }
    }

    Rectangle {
        id: knob
        width: 18; height: 18; radius: 9
        color: "white"
        border.color: Theme.border
        border.width: 0.5
        x: track.width * root._norm - width / 2
        anchors.verticalCenter: parent.verticalCenter
scale: drag.containsMouse ? 1.15 : 1.0
        Behavior on scale { NumberAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic } }
        Behavior on x      { NumberAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic } }
    }

    MouseArea {
        id: drag
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.SizeHorCursor : Qt.ArrowCursor
        enabled: root.enabled
        onPositionChanged: function(mouse) {
            const t = Math.max(0, Math.min(1, mouse.x / width));
            const v = root.from + t * (root.to - root.from);
            root.value = v;
            root.moved(v);
        }
        onPressed: function(mouse) {
            const t = Math.max(0, Math.min(1, mouse.x / width));
            root.value = root.from + t * (root.to - root.from);
        }
    }
}
