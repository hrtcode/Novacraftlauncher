import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 服务器：服务器列表（直连 / 收藏 / 历史）
Item {
    id: root
    anchors.fill: parent
    property var servers: ServerManager.servers

    Component.onCompleted: {
        ServerManager.refresh();
    }

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacingXl
            spacing: Theme.spacingLg

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "服务器"
                    font.pixelSize: Theme.fontXxl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Text {
                    text: "· " + root.servers.length + " 个"
                    color: Theme.textTertiary
                    font.pixelSize: Theme.fontLg
                }
                Item { Layout.fillWidth: true }
                MacButton {
                    text: "添加服务器"
                    variant: "filled"
                    onClicked: addPopup.visible = true
                }
            }

            // 添加服务器弹窗
            Popup {
                id: addPopup
                anchors.centerIn: parent
                width: 400
                height: 320
                padding: 0
                modal: true
                focus: true
                closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
                background: Rectangle { color: "transparent" }
                contentItem: GlassCard {
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.85
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingXl
                        spacing: Theme.spacing
                        Text {
                            text: "添加服务器"
                            font.pixelSize: Theme.fontXl
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text { text: "服务器名称"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm }
                        MacTextField { id: srvName; Layout.fillWidth: true; placeholder: "我的世界服务器" }
                        Text { text: "服务器地址"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm }
                        MacTextField { id: srvAddr; Layout.fillWidth: true; placeholder: "play.example.com" }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "端口"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm }
                            MacTextField { id: srvPort; Layout.fillWidth: true; text: "25565" }
                        }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Layout.fillWidth: true
                            Item { Layout.fillWidth: true }
                            MacButton {
                                text: "取消"
                                variant: "ghost"
                                onClicked: addPopup.visible = false
                            }
                            MacButton {
                                text: "保存"
                                variant: "filled"
                                onClicked: {
                                    if (srvAddr.text !== "")
                                        ServerManager.addServer(srvName.text || "未命名",
                                                                 srvAddr.text,
                                                                 parseInt(srvPort.text) || 25565);
                                    addPopup.visible = false;
                                }
                            }
                        }
                    }
                }
            }

            // 服务器列表
            GlassCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cornerRadius: Theme.radiusLg

                ListView {
                    anchors.fill: parent
                    anchors.margins: Theme.spacing
                    clip: true
                    spacing: 8
                    model: root.servers
                    delegate: GlassCard {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 72
                        cornerRadius: Theme.radius
                        tintOpacity: 0.45
                        interactive: true
                        onClicked: window.showToast("正在连接: " + modelData.address)

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacing
                            spacing: Theme.spacing

                            Rectangle {
                                width: 44; height: 44; radius: 22
                                color: modelData.status === "online" ? Theme.success
                                      : modelData.status === "checking" ? Theme.warning
                                      : Theme.danger
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.address.charAt(0).toUpperCase()
                                    color: "white"
                                    font.weight: Font.DemiBold
                                }
                            }
                            ColumnLayout {
                                spacing: 2
                                Text {
                                    text: modelData.name
                                    font.pixelSize: Theme.fontMd
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Text {
                                    text: modelData.address + ":" + modelData.port
                                    font.pixelSize: Theme.fontSm
                                    color: Theme.textTertiary
                                    font.family: "Consolas, Menlo, monospace"
                                }
                            }
                            Item { Layout.fillWidth: true }
                            StatusBadge {
                                kind: modelData.status === "online" ? "success"
                                      : modelData.status === "checking" ? "paused" : "error"
                                text: modelData.status === "online" ? ("在线 · " + modelData.players + "人")
                                      : modelData.status === "checking" ? "检查中…"
                                      : "离线"
                            }
                            MacButton {
                                text: "刷新"
                                variant: "ghost"
                                size: "sm"
                                onClicked: ServerManager.checkServer(modelData.address, modelData.port)
                            }
                            MacButton {
                                text: "删除"
                                variant: "ghost"
                                size: "sm"
                                onClicked: ServerManager.removeServer(modelData.address, modelData.port)
                            }
                        }
                    }
                }
            }
        }
    }
}
