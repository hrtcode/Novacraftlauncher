import QtQuick
import NovaCraftLauncher

// Pill badge for status: ready | downloading | launching | error | offline
Rectangle {
    id: root
    property string kind: "ready"     // ready | downloading | launching | error | success | offline
    property string text: ""

    readonly property var _map: ({
        "ready":       { color: "#34c759", text: "Ready" },
        "downloading": { color: "#0a84ff", text: "Downloading" },
        "launching":   { color: "#bf5af2", text: "Launching" },
        "error":       { color: "#ff3b30", text: "Error" },
        "success":     { color: "#34c759", text: "Ready" },
        "offline":     { color: "#8e8e93", text: "Offline" },
        "paused":      { color: "#ff9f0a", text: "Paused" }
    })
    readonly property var _d: _map[kind] || _map["ready"]

    height: 28
    implicitWidth: row.implicitWidth + 24
    radius: 14
    color: Qt.rgba(_d.color.r, _d.color.g, _d.color.b, 0.14)
    border.width: 1
    border.color: Qt.rgba(_d.color.r, _d.color.g, _d.color.b, 0.30)

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8
        Rectangle {
            width: 8; height: 8; radius: 4
            color: root._d.color
            anchors.verticalCenter: parent.verticalCenter
            SequentialAnimation on opacity {
                loops: Animation.Infinite
                running: root.kind === "downloading" || root.kind === "launching"
                NumberAnimation { from: 0.4; to: 1.0; duration: 700; easing.type: Easing.InOutSine }
                NumberAnimation { from: 1.0; to: 0.4; duration: 700; easing.type: Easing.InOutSine }
            }
        }
        Text {
            text: root.text || root._d.text
            color: root._d.color
            font.pixelSize: 12
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
