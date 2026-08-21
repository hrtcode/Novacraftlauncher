import QtQuick
import QtQuick.Controls
import NovaCraftLauncher

// A macOS-style button: pill, subtle gradient, snappy press feedback, ripple-free.
// Variants: filled | tinted | ghost
// Sizes:    sm | md | lg
Rectangle {
    id: root
    property string text: "Button"
    property string variant: "filled"   // filled | tinted | ghost | danger
    property string size: "md"          // sm | md | lg
    property string iconSource: ""      // QML resource URL
    property bool   primary: variant === "filled"
    property bool   loading: false
    property bool   enabled: true
    property alias  pressed: area.pressed
    signal clicked()

    readonly property var _sizeMap: ({
        "sm": { h: 26,  px: 12, fs: 11, iconSize: 12, radius: 7  },
        "md": { h: 32,  px: 16, fs: 13, iconSize: 14, radius: 9  },
        "lg": { h: 44,  px: 22, fs: 15, iconSize: 18, radius: 12 }
    })
    readonly property var _s: _sizeMap[size] || _sizeMap["md"]

    implicitHeight: _s.h
    implicitWidth:  Math.max(_s.h, contentRow.implicitWidth + _s.px * 2)
    radius: _s.radius
    color: {
        if (!enabled) return Qt.lighter(Theme.surfaceAlt, 1.02);
        if (variant === "filled" || variant === "danger") {
            if (area.pressed) return Qt.darker(baseColor, 1.10);
            if (area.containsMouse) return Qt.lighter(baseColor, 1.06);
            return baseColor;
        }
        if (variant === "tinted") {
            if (area.pressed) return Qt.darker(Theme.accentSoft, 1.10);
            if (area.containsMouse) return Qt.lighter(Theme.accentSoft, 1.05);
            return Theme.accentSoft;
        }
        // ghost
        if (area.pressed) return Theme.pressed;
        if (area.containsMouse) return Theme.hover;
        return "transparent";
    }
    border.width: variant === "ghost" ? 1 : 0
    border.color: Theme.border

    readonly property color baseColor:
        variant === "danger" ? Theme.danger : Theme.accent

    Behavior on color {
        ColorAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic }
    }

    scale: area.pressed ? 0.97 : 1.0
    Behavior on scale {
        NumberAnimation { duration: Theme.durFast; easing.type: Easing.OutCubic }
    }

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: 6
        Image {
            visible: root.iconSource !== ""
            source: root.iconSource
            width:  root._s.iconSize
            height: root._s.iconSize
            fillMode: Image.PreserveAspectFit
            sourceSize: Qt.size(root._s.iconSize * 2, root._s.iconSize * 2)
            smooth: true
            anchors.verticalCenter: parent.verticalCenter
            layer.enabled: true
            layer.smooth: true
        }
        Text {
            text: root.text
            font.family: Qt.application.font.family
            font.pixelSize: root._s.fs
            font.weight: variant === "filled" ? Font.DemiBold : Font.Medium
            color: {
                if (!root.enabled) return Theme.textTertiary;
                if (variant === "filled" || variant === "danger") return "white";
                if (variant === "tinted") return Theme.accent;
                return Theme.textPrimary;
            }
            anchors.verticalCenter: parent.verticalCenter
            Behavior on color {
                ColorAnimation { duration: Theme.durFast }
            }
        }
        BusyIndicator {
            visible: root.loading
            running: root.loading
            anchors.verticalCenter: parent.verticalCenter
            width: root._s.iconSize; height: root._s.iconSize
        }
    }

    // Subtle inner highlight for the filled look
    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        visible: variant === "filled" || variant === "danger"
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.18)
        anchors.margins: 1
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        enabled: root.enabled && !root.loading
        onClicked: root.clicked()
    }
}
