import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 帮助：入门教程 / FAQ / 关于
Item {
    id: root
; anchors.fill: parent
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

                // 顶部 banner
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.topMargin: Theme.spacingLg
                    implicitHeight: 140
                    cornerRadius: Theme.radius2xl
                    tintOpacity: 0.55
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingXl
                        spacing: Theme.spacingXl
                        Rectangle {
                            width: 80; height: 80; radius: 22
                            color: "transparent"
                            border.width: 2
                            border.color: "#1d1d1f"
Text {
                                anchors.centerIn: parent
                                text: "N"
                                color: "#1d1d1f"
                                font.pixelSize: 36
                                font.weight: Font.Black
                            }
                        }
                        ColumnLayout {
                            spacing: 4
                            Text {
                                text: "Nova Craft 启动器 · 帮助"
                                font.pixelSize: Theme.fontDisplay
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Text {
                                text: "从安装到联机，一切你需要知道的"
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontLg
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                // 快速入门
                Text {
                    text: "快速入门"
                    font.pixelSize: Theme.fontXl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                    Layout.leftMargin: Theme.spacingXl
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    spacing: Theme.spacing
                    Repeater {
                        model: [
                            { num: "1", title: "添加账号",     desc: "在「账户」里添加离线/Microsoft/第三方账号", page: "accounts" },
                            { num: "2", title: "选择版本",     desc: "在「主页」选一个已安装的 MC 版本",     page: "home" },
                            { num: "3", title: "安装 Mod",     desc: "在「资源中心」搜索并安装你想要的 Mod",   page: "resources" },
                            { num: "4", title: "开一把游戏",   desc: "回到「主页」点击「启动游戏」",          page: "home" }
                        ]
                        delegate: GlassCard {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 120
                            cornerRadius: Theme.radiusLg
                            tintOpacity: 0.45
                            interactive: true
                            onClicked: window.currentPage = modelData.page
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: Theme.spacing
                                spacing: 6
                                RowLayout {
                                    Rectangle {
                                        width: 30; height: 30; radius: 15
                                        color: Theme.accent
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.num
                                            color: "white"
                                            font.weight: Font.DemiBold
                                            font.pixelSize: 13
                                        }
                                    }
                                    Text {
                                        text: modelData.title
                                        font.pixelSize: Theme.fontLg
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }
                                }
                                Text {
                                    text: modelData.desc
                                    color: Theme.textSecondary
                                    font.pixelSize: Theme.fontSm
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                }
                            }
                        }
                    }
                }

                // FAQ
                Text {
                    text: "常见问题"
                    font.pixelSize: Theme.fontXl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                    Layout.leftMargin: Theme.spacingXl
                    Layout.topMargin: Theme.spacingLg
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    spacing: 8
                    Repeater {
                        model: [
                            { q: "下载速度很慢怎么办？", a: "在「设置」里把并发数调到 8 或更高，启用多 range 下载。我们用 HTTP Range 把每个文件拆成 8 段并发拉。" },
                            { q: "EasyTier 联机连不上？", a: "确认所有玩家用相同的「网络名」+「网络密钥」，且都填了公共服务器 tcp://public.easytier.cn:11010。详细日志在联机页面底部。" },
                            { q: "如何安装 Forge / Fabric？", a: "在「主页」点击「可用版本」下的对应卡片即可一键安装对应加载器。" },
                            { q: "正版账号怎么登录？", a: "目前 Microsoft 登录为演示流程。生产环境请接入真实的 OAuth Device Code 流程。" },
                            { q: "怎么换 Java 版本？", a: "「设置 → Java」会扫描系统所有 JDK，选一个就行；1.17+ 需要 JDK 17/21，老版本用 JDK 8。" }
                        ]
                        delegate: GlassCard {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 80
                            cornerRadius: Theme.radius
                            tintOpacity: 0.40
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: Theme.spacing
                                spacing: 4
                                Text {
                                    text: "Q. " + modelData.q
                                    font.pixelSize: Theme.fontMd
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Text {
                                    text: "A. " + modelData.a
                                    color: Theme.textSecondary
                                    font.pixelSize: Theme.fontSm
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }

                // 关于
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.bottomMargin: Theme.spacingXl
                    Layout.topMargin: Theme.spacing
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 120
                    tintOpacity: 0.50
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 4
                        Text {
                            text: "关于 Nova Craft 启动器"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "版本 1.0 · 基于 Qt 6 + QML 构建 · 开源 MIT 协议"
                            color: Theme.textSecondary
                            font.pixelSize: Theme.fontSm
                        }
                        Text {
                            text: "致谢：PCL2 (龙腾猫跃) · Modrinth · CurseForge · Mojang · EasyTier · Nova Craft 团队"
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                        }
                    }
                }
            }
        }
    }
}
