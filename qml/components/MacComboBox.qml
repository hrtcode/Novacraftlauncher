import QtQuick
import QtQuick.Controls
import NovaCraftLauncher

// A simple pill-style combo box that displays a string list. Avoids the
// default platform look and feels consistent with MacButton.
Rectangle {
    id: root
    property var   model: []
    property int   currentIndex: 0
    property string placeholder: ""
    property int   fieldHeight: 34
    // currentIndex 改变时 property 会自动 emit currentIndexChanged，无需手动声明 signal

    implicitHeight: fieldHeight
    implicitWidth: 180
    radius: Theme.radius
    color: popup.visible ? Theme.surfaceRaised : Theme.surfaceAlt
    border.width: 1
    border.color: popup.visible ? Theme.accent : Theme.border

    Behavior on border.color { ColorAnimation { duration: Theme.durFast } }
    Behavior on color        { ColorAnimation { duration: Theme.durFast } }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Text {
            text: root.currentIndex >= 0 && root.currentIndex < root.model.length
                  ? root.model[root.currentIndex] : root.placeholder
            color: Theme.textPrimary
            font.pixelSize: Theme.fontMd
        }
    }

    Text {
        text: "\u25BE"
        font.pixelSize: 12
        color: Theme.textSecondary
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        rotation: popup.visible ? 180 : 0
        Behavior on rotation { NumberAnimation { duration: Theme.dur; easing.type: Easing.OutCubic } }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: popup.visible = !popup.visible
    }

    Popup {
        id: popup
        y: parent.height + 4
        width: parent.width
        padding: 6
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        background: Rectangle {
            color: Theme.surfaceRaised
            radius: Theme.radius
            border.color: Theme.border
            border.width: 1
        }
        contentItem: Column {
            spacing: 2
            Repeater {
                model: root.model
                delegate: Rectangle {
                    width: popup.width - 12
                    height: 28
                    radius: 6
                    color: ma.containsMouse ? Theme.hover : "transparent"
                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontMd
                    }
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.currentIndex = index;
                            // root.currentIndex 的赋值会自动 emit currentIndexChanged
                            popup.visible = false;
                        }
                    }
                }
            }
        }
    }
}
