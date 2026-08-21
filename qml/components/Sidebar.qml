import QtQuick
import QtQuick.Layouts
import NovaCraftLauncher

// BHL 浅色玻璃侧边栏：极浅灰 #e8e8eb + 深色文字
Rectangle {
    id: root
    property string currentPage: "home"
    property string playerName: "玩家"
    property color  playerColor: "#0a84ff"
    property string avatarLetter: "P"

    signal pageSelected(string name)

    color: Theme.sidebarBg

    // 右 1px 分隔
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 1
        color: Theme.sidebarDivider
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 品牌区
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                spacing: 10

                Image {
                    width: 28; height: 28
                    source: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/logo.svg"
                    sourceSize: Qt.size(56, 56)
                    smooth: true
                    fillMode: Image.PreserveAspectFit
                }
                Text {
                    text: "Nova Craft"
                    font.pixelSize: Theme.fontMd
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Item { Layout.fillWidth: true }
            }
        }

        // 1px 分隔
        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.sidebarDivider }

        // 导航
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 10
            Layout.bottomMargin: 10
            clip: true
            spacing: 2
            model: [
                { id: "home",        label: "主页",       key: "1",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/home.svg" },
                { id: "resources",   label: "资源中心",   key: "3",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/resources.svg" },
                { id: "lobby",       label: "联机大厅",   key: "4",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/lobby.svg" },
                { id: "worlds",      label: "我的世界",   key: "5",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/worlds.svg" },
                { id: "servers",     label: "服务器",     key: "6",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/servers.svg" },
                { id: "modpacks",    label: "整合包",     key: "7",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/modpacks.svg" },
                { id: "localserver", label: "本地服务端", key: "8",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/servers.svg" },
                { id: "music",       label: "音乐",       key: "M",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/music.svg" },
                { id: "crash",       label: "崩溃分析",   key: "C",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/crash.svg" },
                { id: "accounts",    label: "账户",       key: "A",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/account.svg" }
            ]

            delegate: Item {
                Accessible.ignored: true   // 不让 Qt 6 自动给带 icon 的 item 加 "【图标】..." a11y 前缀
                width: list.width
                height: 36

                // hover / selected 矩形
                Rectangle {
                    id: row
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    radius: 8
                    color: modelData.id === root.currentPage ? Theme.accentSoft
                          : hover.containsMouse ? Qt.rgba(0, 0, 0, 0.05)
                          : "transparent"
                    Behavior on color { ColorAnimation { duration: Theme.durFast } }
                }

                // selected 时左侧蓝条
                Rectangle {
                    visible: modelData.id === root.currentPage
                    width: 3
                    height: 18
                    radius: 2
                    color: Theme.accent
                    anchors.left: row.left
                    anchors.leftMargin: -3
                    anchors.verticalCenter: parent.verticalCenter
                }

                Image {
                    id: navIcon
                    source: modelData.icon
                    sourceSize: Qt.size(18, 18)
                    width: 18; height: 18
                    smooth: true
                    anchors.left: parent.left
                    anchors.leftMargin: 24
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: modelData.id === root.currentPage ? 1.0
                           : hover.containsMouse ? 0.9 : 0.55
                    Behavior on opacity { NumberAnimation { duration: Theme.durFast } }
                }

                Text {
                    text: modelData.label
                    color: modelData.id === root.currentPage ? Theme.textPrimary : Theme.textSecondary
                    font.pixelSize: Theme.fontMd
                    font.weight: modelData.id === root.currentPage ? Font.DemiBold : Font.Medium
                    anchors.left: navIcon.right
                    anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    Behavior on color { ColorAnimation { duration: Theme.durFast } }
                }
                Text {
                    text: modelData.key
                    color: modelData.id === root.currentPage
                           ? Theme.textSecondary
                           : Theme.textTertiary
                    font.pixelSize: 10
                    anchors.right: parent.right
                    anchors.rightMargin: 22
                    anchors.verticalCenter: parent.verticalCenter
                }
                MouseArea {
                    id: hover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.pageSelected(modelData.id)
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.sidebarDivider }

        // 玩家卡片
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 60

            Rectangle {
                anchors.fill: parent
                anchors.margins: 10
                radius: 10
                color: Qt.rgba(1, 1, 1, 0.55)
                border.width: 1
                border.color: Qt.rgba(0, 0, 0, 0.07)

                Rectangle {
                    width: 32; height: 32
                    radius: 16
                    color: root.playerColor
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 10
                    Text {
                        anchors.centerIn: parent
                        text: root.avatarLetter
                        color: "white"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
                Column {
                    anchors.left: parent.left
                    anchors.leftMargin: 52
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    Text {
                        text: root.playerName
                        font.pixelSize: Theme.fontMd
                        font.weight: Font.Medium
                        color: Theme.textPrimary
                    }
                    Text {
                        text: "已登录"
                        font.pixelSize: Theme.fontXs
                        color: Theme.textTertiary
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.pageSelected("accounts")
                }
            }
        }
    }
}
