import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NovaCraftLauncher

// 设置
Item {
    id: root
; anchors.fill: parent
    property var javaList: JavaUtils.found
    property string currentJava: JavaUtils.current
    property int ramGb: 4
    property bool closeOnLaunch: false
    property bool showSnapshots: true
    property int maxParallel: DownloadManager.maxParallel
    property string easytierPath: EasyTierManager.easytierPath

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

                Text {
                    text: "设置"
                    font.pixelSize: Theme.fontXxl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                    Layout.topMargin: Theme.spacingXl
                    Layout.leftMargin: Theme.spacingXl
                }

                // Java
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 150
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        Text {
                            text: "Java"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "检测到 " + root.javaList.length + " 个 Java 安装"
                            font.pixelSize: Theme.fontSm
                            color: Theme.textTertiary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            MacComboBox {
                                Layout.fillWidth: true
                                model: root.javaList
                                currentIndex: Math.max(0, root.javaList.indexOf(root.currentJava))
                                onCurrentIndexChanged: {
                                    if (currentIndex >= 0 && currentIndex < root.javaList.length)
                                        JavaUtils.current = root.javaList[currentIndex];
                                }
                            }
                            MacButton {
                                text: "重新扫描"
                                variant: "ghost"
                                onClicked: JavaUtils.scan()
                            }
                        }
                    }
                }

                // 内存
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 130
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        Text {
                            text: "内存"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "分配给 Minecraft 的内存 (GB) · 建议 4-8 GB"
                            font.pixelSize: Theme.fontSm
                            color: Theme.textTertiary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            MacSlider {
                                Layout.fillWidth: true
                                from: 1; to: 16
                                value: root.ramGb
                                onMoved: root.ramGb = Math.round(value)
                            }
                            Text {
                                text: root.ramGb + " GB"
                                font.pixelSize: Theme.fontMd
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                                Layout.preferredWidth: 60
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                    }
                }

                // 下载
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 110
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        Text {
                            text: "下载"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "最大并发下载任务 (1-16) · 调高可获得更快的速度"
                            font.pixelSize: Theme.fontSm
                            color: Theme.textTertiary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            MacSlider {
                                Layout.fillWidth: true
                                from: 1; to: 16
                                value: root.maxParallel
                                onMoved: {
                                    root.maxParallel = Math.round(value);
                                    DownloadManager.maxParallel = root.maxParallel;
                                }
                            }
                            Text {
                                text: root.maxParallel
                                font.pixelSize: Theme.fontMd
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                                Layout.preferredWidth: 40
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                    }
                }

                // EasyTier
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 150
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        Text {
                            text: "EasyTier 联机"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "指定 easytier-core.exe 路径（从 easytier.cn 下载）"
                            font.pixelSize: Theme.fontSm
                            color: Theme.textTertiary
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            MacTextField {
                                Layout.fillWidth: true
                                text: root.easytierPath
                                onEditingFinished: EasyTierManager.easytierPath = text
                            }
                            MacButton {
                                text: "自动查找"
                                variant: "tinted"
                                onClicked: EasyTierManager.detectEasytier()
                            }
                        }
                    }
                }

                // 开关
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 130
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "显示快照版"; font.pixelSize: Theme.fontMd; color: Theme.textPrimary }
                            Item { Layout.fillWidth: true }
                            MacToggle {
                                checked: root.showSnapshots
                                onToggled: root.showSnapshots = checked
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.glassDivider }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "游戏启动后关闭启动器"; font.pixelSize: Theme.fontMd; color: Theme.textPrimary }
                            Item { Layout.fillWidth: true }
                            MacToggle {
                                checked: root.closeOnLaunch
                                onToggled: root.closeOnLaunch = checked
                            }
                        }
                    }
                }

                // Java 下载
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 100
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "Java 自动下载（Adoptium）"; font.pixelSize: Theme.fontMd; color: Theme.textPrimary }
                            Item { Layout.fillWidth: true }
                            MacButton {
                                text: JavaDownloader.busy ? "下载中..." : "下载 JDK 17"
                                enabled: !JavaDownloader.busy
                                onClicked: JavaDownloader.downloadAdoptium(17)
                            }
                            MacButton {
                                text: "下载 JDK 21"
                                variant: "tinted"
                                enabled: !JavaDownloader.busy
                                onClicked: JavaDownloader.downloadAdoptium(21)
                            }
                        }
                        Text {
                            text: JavaDownloader.busy
                                  ? "已下载 %1 MB / %2 MB → %3".arg(JavaDownloader.bytesDownloaded / 1024 / 1024).arg(JavaDownloader.bytesTotal / 1024 / 1024).arg(JavaDownloader.targetPath)
                                  : "安装到：%1".arg(JavaDownloader.targetPath || JavaUtils.defaultJavaPath())
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                        }
                    }
                }

                // 背景与主题
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 200
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 8
                        Text { text: "背景与主题"; font.pixelSize: Theme.fontLg; font.weight: Font.DemiBold; color: Theme.textPrimary }
                        RowLayout {
                            spacing: 8
                            Text { text: "预设"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm }
                            Repeater {
                                model: BackgroundManager.presets
                                delegate: MacButton {
                                    text: modelData
                                    variant: modelData === BackgroundManager.preset ? "filled" : "tinted"
                                    onClicked: BackgroundManager.preset = modelData
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "透明度"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 60 }
                            MacSlider {
                                Layout.fillWidth: true
                                from: 0; to: 1; value: BackgroundManager.opacity
                                onValueChanged: BackgroundManager.opacity = value
                            }
                            Text { text: Math.round(BackgroundManager.opacity * 100) + "%"; color: Theme.textPrimary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 40 }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "色相偏移"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 60 }
                            MacSlider {
                                Layout.fillWidth: true
                                from: 0; to: 360; value: BackgroundManager.hueShift
                                onValueChanged: BackgroundManager.hueShift = value
                            }
                            Text { text: BackgroundManager.hueShift + "°"; color: Theme.textPrimary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 40 }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "饱和度"; color: Theme.textSecondary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 60 }
                            MacSlider {
                                Layout.fillWidth: true
                                from: 0; to: 200; value: BackgroundManager.saturation
                                onValueChanged: BackgroundManager.saturation = value
                            }
                            Text { text: BackgroundManager.saturation + "%"; color: Theme.textPrimary; font.pixelSize: Theme.fontSm; Layout.preferredWidth: 40 }
                        }
                    }
                }

                // 关于
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.bottomMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    tintOpacity: 0.50
                    implicitHeight: 120
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 4
                        Text { text: "Nova Craft 启动器"; font.pixelSize: Theme.fontLg; font.weight: Font.DemiBold; color: Theme.textPrimary }
                        Text { text: "版本 %1 · %2 · Qt %3 on %4".arg(AppVersion).arg(AppBuildDate).arg(Qt.application.version).arg(Qt.platform.os); color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                        Text { text: "数据目录: " + AppDataDir; color: Theme.textTertiary; font.pixelSize: Theme.fontSm; elide: Text.ElideMiddle; Layout.fillWidth: true }
                        Text { text: "当前实例: " + InstanceManager.currentInstance + "（共 " + InstanceManager.instances.length + " 个）"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                    }
                }
            }
        }
    }
}
