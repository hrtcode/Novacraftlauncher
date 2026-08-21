import QtQuick
import NovaCraftLauncher

// macOS-style switch. Smooth spring animation, accessible.
Item {
    id: root
    property bool checked: false
    property bool enabled: true
    property color onColor: Theme.success
    property color knobColor: "white"
    signal toggled(bool value)

    width: 38
    height: 22

    Rectangle {
        id: track
        anchors.fill: parent
        radius: height / 2
        color: {
            if (!root.enabled) return Qt.lighter(Theme.surfaceAlt, 1.05);
            if (root.checked) return root.onColor;
            return Theme.surfaceSunken;
        }
        border.width: 1
        border.color: root.checked ? Qt.rgba(0,0,0,0.08) : Theme.border
        Behavior on color { ColorAnimation { duration: Theme.dur; easing.type: Easing.OutCubic } }
        Behavior on border.color { ColorAnimation { duration: Theme.dur } }
    }

    Rectangle {
        id: knob
        width: parent.height - 4
        height: width
        radius: width / 2
        color: root.knobColor
        y: 2
        x: root.checked ? (parent.width - width - 2) : 2
        Behavior on x { NumberAnimation { duration: Theme.dur; easing.type: Easing.OutBack; easing.overshoot: 1.4 } }
}

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            root.checked = !root.checked;
            root.toggled(root.checked);
        }
    }
}
