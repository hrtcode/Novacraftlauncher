import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 联机大厅：基于 EasyTier 的虚拟局域网
Item {
    id: root
; anchors.fill: parent
    property bool   running: EasyTierManager.running
    property string networkName: EasyTierManager.networkName
    property string networkSecret: EasyTierManager.networkSecret
    property string localIp: EasyTierManager.localVirtualIp
    property var    peers: EasyTierManager.peers
    property string status: EasyTierManager.status
    property string roomCode: EasyTierManager.lastRoomCode
    property string connectionString: EasyTierManager.connectionString
    property var    peerServers: EasyTierManager.peerServers
    property bool   installed: EasyTierManager.isInstalled()

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: parent.width
                spacing: Theme.spacingLg

                // ── 顶部：状态条 + 大按钮 ───────────────────────────
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.topMargin: Theme.spacingLg

                    GlassCard {
                        anchors.fill: parent
                        cornerRadius: Theme.radius2xl
                        tintOpacity: 0.60

                        // 装饰光斑
                        Rectangle {
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: parent.width * 0.4
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: "transparent" }
                                GradientStop { position: 1.0; color: Qt.rgba(10/255, 132/255, 1, 0.30) }
                            }
                            radius: Theme.radius2xl
                            clip: true
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacingXl
                            spacing: Theme.spacing

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing
                                Text {
                                    text: "联机大厅"
                                    font.pixelSize: Theme.fontDisplay
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                StatusBadge {
                                    kind: root.running ? "success" : (root.installed ? "offline" : "error")
                                    text: root.running ? "已连接" : (root.installed ? "未连接" : "未安装 EasyTier")
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    visible: root.running && root.localIp
                                    text: "本机虚拟IP: " + root.localIp
                                    font.pixelSize: Theme.fontLg
                                    font.weight: Font.DemiBold
                                    color: Theme.accent
                                }
                            }
                            Text {
                                text: root.status
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontMd
                            }
                            Item { Layout.fillHeight: true }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing
                                MacButton {
                                    text: root.running ? "停止联机" : "开启联机"
                                    variant: root.running ? "danger" : "filled"
                                    size: "lg"
                                    iconSource: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/play.svg"
                                    onClicked: {
                                        if (root.running) EasyTierManager.stop();
                                        else EasyTierManager.start();
                                    }
                                }
                                MacButton {
                                    text: "生成新房间码"
                                    variant: "tinted"
                                    size: "lg"
                                    enabled: !root.running
                                    onClicked: EasyTierManager.generateRoomCode()
                                }
                                MacButton {
                                    text: "复制邀请"
                                    variant: "ghost"
                                    size: "lg"
                                    enabled: root.running
                                    onClicked: {
                                        if (root.localIp)
                                            window.showToast("已复制: " + root.localIp);
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                MacButton {
                                    text: "启动游戏"
                                    variant: "tinted"
                                    size: "lg"
                                    enabled: root.running
                                    onClicked: {
                                        LauncherManager.launch();
                                        window.showToast("启动 MC，请在游戏中按多人游戏 → 直接连接");
                                    }
                                }
                            }
                        }
                    }
                }

                // ── 网络配置 + 节点列表 ────────────────────────────
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    spacing: Theme.spacingLg

                    // 左侧：配置
                    GlassCard {
                        Layout.preferredWidth: 380
                        Layout.preferredHeight: 360
                        cornerRadius: Theme.radiusLg

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacingLg
                            spacing: Theme.spacingMd

                            Text {
                                text: "房间设置"
                                font.pixelSize: Theme.fontLg
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Text {
                                text: "把网络名和密钥告诉朋友，他们就能加入。"
                                color: Theme.textTertiary
                                font.pixelSize: Theme.fontSm
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Text {
                                text: "网络名"
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontSm
                            }
                            MacTextField {
                                Layout.fillWidth: true
                                text: root.networkName
                                onEditingFinished: EasyTierManager.networkName = text
                            }
                            Text {
                                text: "房间密钥"
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontSm
                            }
                            MacTextField {
                                Layout.fillWidth: true
                                text: root.networkSecret
                                onEditingFinished: EasyTierManager.networkSecret = text
                            }
                            Text {
                                text: "公共服务器（每行一个）"
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontSm
                            }
                            MacTextField {
                                Layout.fillWidth: true
                                fieldHeight: 80
                                text: root.peerServers.join("\n")
                                onEditingFinished: {
                                    const list = text.split('\n');
                                    const cleaned = [];
                                    for (const s of list) if (s.trim()) cleaned.push(s.trim());
                                    EasyTierManager.peerServers = cleaned;
                                }
                            }
                            Item { Layout.fillHeight: true }
                            Text {
                                text: "邀请码：" + root.connectionString
                                font.family: "Consolas, Menlo, monospace"
                                font.pixelSize: Theme.fontSm
                                color: Theme.textTertiary
                                wrapMode: Text.WrapAnywhere
                                Layout.fillWidth: true
                            }
                        }
                    }

                    // 右侧：peer 列表
                    GlassCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 360
                        cornerRadius: Theme.radiusLg

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacingLg
                            spacing: Theme.spacing

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "房间成员 (" + root.peers.length + ")"
                                    font.pixelSize: Theme.fontLg
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Item { Layout.fillWidth: true }
                                MacButton {
                                    text: "刷新"
                                    variant: "ghost"
                                    size: "sm"
                                    onClicked: EasyTierManager.refreshPeers()
                                }
                            }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.peers
                                spacing: 6

                                delegate: GlassCard {
                                    required property var modelData
                                    width: ListView.view.width
                                    implicitHeight: 56
                                    cornerRadius: Theme.radius
                                    tintOpacity: 0.50
                                    interactive: !modelData.isLocal
                                    onClicked: window.showToast("虚拟IP: " + modelData.ipv4)

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: Theme.spacing
                                        spacing: Theme.spacing

                                        Rectangle {
                                            width: 36; height: 36; radius: 18
                                            color: modelData.isLocal ? Theme.accent : Theme.success
                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData.hostname ? modelData.hostname.charAt(0).toUpperCase() : "?"
                                                color: "white"
                                                font.weight: Font.DemiBold
                                            }
                                        }
                                        ColumnLayout {
                                            spacing: 1
                                            Text {
                                                text: (modelData.isLocal ? "本机 · " : "") + (modelData.hostname || "(未命名)")
                                                font.pixelSize: Theme.fontMd
                                                font.weight: Font.DemiBold
                                                color: Theme.textPrimary
                                            }
                                            Text {
                                                text: modelData.ipv4 + (modelData.tunnel ? " · " + modelData.tunnel : "")
                                                font.pixelSize: Theme.fontSm
                                                color: Theme.textTertiary
                                            }
                                        }
                                        Item { Layout.fillWidth: true }
                                        Text {
                                            text: modelData.latencyMs.toFixed(0) + "ms"
                                            font.pixelSize: Theme.fontSm
                                            color: modelData.latencyMs < 30 ? Theme.success
                                                  : modelData.latencyMs < 80 ? Theme.warning
                                                  : Theme.danger
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // ── 快速使用指南 ────────────────────────────────
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.bottomMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 130

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: Theme.spacing

                        Text {
                            text: "使用流程"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            Repeater {
                                model: [
                                    { step: "1", title: "启动联机", desc: "在房间里点「开启联机」" },
                                    { step: "2", title: "告诉朋友", desc: "把网络名和密钥发过去" },
                                    { step: "3", title: "加入网络", desc: "朋友在自己机器上填相同网络名/密钥" },
                                    { step: "4", title: "开始游戏", desc: "本机启动 MC，朋友们用虚拟IP加入" }
                                ]
                                delegate: GlassCard {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 64
                                    cornerRadius: Theme.radius
                                    tintOpacity: 0.45

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        spacing: 10
                                        Rectangle {
                                            width: 28; height: 28; radius: 14
                                            color: Theme.accent
                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData.step
                                                color: "white"
                                                font.weight: Font.DemiBold
                                                font.pixelSize: 12
                                            }
                                        }
                                        ColumnLayout {
                                            spacing: 0
                                            Layout.fillWidth: true
                                            Text {
                                                text: modelData.title
                                                font.pixelSize: Theme.fontSm
                                                font.weight: Font.DemiBold
                                                color: Theme.textPrimary
                                            }
                                            Text {
                                                text: modelData.desc
                                                font.pixelSize: 10
                                                color: Theme.textTertiary
                                                wrapMode: Text.WordWrap
                                                Layout.fillWidth: true
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
