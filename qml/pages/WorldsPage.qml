import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 我的世界：存档、截图、备份
Item {
    id: root
    anchors.fill: parent
    property string currentVersion: VersionManager.currentVersionId || "1.20.1"
    property var worlds: WorldManager.worlds
    property var screenshots: ScreenshotManager.screenshots

    Component.onCompleted: {
        WorldManager.refresh(currentVersion);
        ScreenshotManager.refresh(currentVersion);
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
                    text: "我的世界"
                    font.pixelSize: Theme.fontXxl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Text {
                    text: "· 当前版本: " + root.currentVersion
                    color: Theme.textTertiary
                    font.pixelSize: Theme.fontMd
                }
                Item { Layout.fillWidth: true }
                MacButton {
                    text: "刷新"
                    variant: "ghost"
                    size: "sm"
                    onClicked: {
                        WorldManager.refresh(root.currentVersion);
                        ScreenshotManager.refresh(root.currentVersion);
                    }
                }
            }

            // KPI 行
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing
                Repeater {
                    model: [
                        { label: "存档",  value: root.worlds.length,        color: Theme.accent },
                        { label: "截图",  value: root.screenshots.length,    color: Theme.purple },
                        { label: "总大小", value: "—",                       color: Theme.success }
                    ]
                    delegate: GlassCard {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 90
                        cornerRadius: Theme.radius
                        tintOpacity: 0.45
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacing
                            spacing: 2
                            Text {
                                text: modelData.label
                                color: Theme.textTertiary
                                font.pixelSize: Theme.fontSm
                            }
                            Text {
                                text: modelData.value
                                color: modelData.color
                                font.pixelSize: 28
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }
            }

            // Tabs
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: ["存档", "截图", "备份"]
                    delegate: GlassCard {
                        required property string modelData
                        required property int index
                        Layout.preferredHeight: 36
                        Layout.preferredWidth: 100
                        cornerRadius: Theme.radius
                        tintOpacity: tabArea.currentIndex === index ? 0.65 : 0.45
                        interactive: true
                        onClicked: tabArea.currentIndex = index
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: tabArea.currentIndex === index ? Theme.accent : Theme.textPrimary
                            font.pixelSize: Theme.fontMd
                            font.weight: tabArea.currentIndex === index ? Font.DemiBold : Font.Medium
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            StackLayout {
                id: tabArea
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: 0

                // 存档
                GlassCard {
                    cornerRadius: Theme.radiusLg
                    ListView {
                        anchors.fill: parent
                        anchors.margins: Theme.spacing
                        clip: true
                        spacing: 8
                        model: root.worlds
                        delegate: GlassCard {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 72
                            cornerRadius: Theme.radius
                            tintOpacity: 0.50
                            interactive: true
                            onClicked: window.showToast("打开存档: " + modelData.name)

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: Theme.spacing
                                spacing: Theme.spacing
                                Rectangle {
                                    width: 48; height: 48; radius: 12
                                    color: modelData.color || Theme.accent
                                    Text {
                                        anchors.centerIn: parent
                                        text: "🌍"
                                        font.pixelSize: 22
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
                                        text: modelData.lastPlayed + " · " + DownloadManager.humanSize(modelData.sizeBytes)
                                        font.pixelSize: Theme.fontSm
                                        color: Theme.textTertiary
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                MacButton {
                                    text: "备份"
                                    variant: "ghost"
                                    size: "sm"
                                    onClicked: WorldManager.backup(modelData.name)
                                }
                                MacButton {
                                    text: "删除"
                                    variant: "ghost"
                                    size: "sm"
                                    onClicked: WorldManager.remove(modelData.name)
                                }
                            }
                        }
                    }
                }

                // 截图
                GlassCard {
                    cornerRadius: Theme.radiusLg
                    GridView {
                        anchors.fill: parent
                        anchors.margins: Theme.spacing
                        cellWidth: 200
                        cellHeight: 130
                        clip: true
                        model: root.screenshots
                        delegate: GlassCard {
                            required property var modelData
                            width: GridView.view.cellWidth - 8
                            height: GridView.view.cellHeight - 8
                            cornerRadius: Theme.radiusSm
                            tintOpacity: 0.30
                            interactive: true
                            onClicked: window.showToast("打开: " + modelData.name)

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 2
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    color: Qt.rgba(0, 0, 0, 0.06)
                                    radius: Theme.radiusSm
                                    Text {
                                        anchors.centerIn: parent
                                        text: "📷"
                                        font.pixelSize: 32
                                        opacity: 0.4
                                    }
                                }
                                Text {
                                    text: modelData.name
                                    color: Theme.textPrimary
                                    font.pixelSize: Theme.fontSm
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }

                // 备份
                GlassCard {
                    cornerRadius: Theme.radiusLg
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingXl
                        spacing: Theme.spacing
                        Text {
                            text: "备份与恢复"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "把当前版本的存档和配置打包到备份目录，方便迁移或还原。"
                            color: Theme.textSecondary
                            font.pixelSize: Theme.fontMd
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        RowLayout {
                            spacing: Theme.spacing
                            MacButton {
                                text: "立即备份"
                                variant: "filled"
                                onClicked: WorldManager.backupAll()
                            }
                            MacButton {
                                text: "打开备份目录"
                                variant: "tinted"
                                onClicked: window.showToast(WorldManager.openBackupDir())
                            }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }
}
