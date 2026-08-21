import QtQuick
import NovaCraftLauncher

// BHL 浅色标题栏：透明 + 1px 底部分隔 + 居中深色标题 + 右侧 2 按钮（最小化 / 关闭，全屏按钮已删）
Rectangle {
    id: root
    property string title: "Nova Craft 启动器"
    implicitHeight: Theme.titlebarHeight
    height: Theme.titlebarHeight
    color: "transparent"

    signal minimizeRequested()
    signal maximizeToggleRequested()
    signal closeRequested()

    // 底部 1px 分隔
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: Qt.rgba(0, 0, 0, 0.08)
    }

    // 居中标题（拖动热区）
    Item {
        id: titleArea
        anchors.left: parent.left
        anchors.right: winButtons.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: 12

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            color: Theme.textPrimary
            font.pixelSize: Theme.fontMd
            font.weight: Font.Medium
            elide: Text.ElideRight
        }
        DragHandler {
            target: null
            onActiveChanged: {
                if (active) window.startSystemMove();
            }
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onDoubleTapped: root.maximizeToggleRequested()
        }
    }

    // 右侧 2 按钮（最小化 / 关闭，全屏按钮已删）
    Item {
        id: winButtons
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 92

        Rectangle {
            id: btnMin
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 46
            color: minMA.containsMouse ? Qt.rgba(0, 0, 0, 0.06) : "transparent"
            Text {
                anchors.centerIn: parent
                text: "\u2014"
                color: Theme.textPrimary
                font.pixelSize: 14
            }
            MouseArea {
                id: minMA
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.ArrowCursor
                onClicked: root.minimizeRequested()
            }
        }
        Rectangle {
            id: btnClose
            anchors.left: btnMin.right
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: closeMA.containsMouse
                       ? Qt.rgba(255, 95, 87, 0.95)
                       : "transparent"
            Text {
                anchors.centerIn: parent
                text: "\u2715"
                color: closeMA.containsMouse ? "white" : Theme.textPrimary
                font.pixelSize: 14
            }
            MouseArea {
                id: closeMA
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.ArrowCursor
                onClicked: root.closeRequested()
            }
        }
    }
}
