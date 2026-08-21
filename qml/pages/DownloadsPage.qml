import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 下载管理
Item {
    id: root
    anchors.fill: parent
    property var tasks: DownloadManager.tasks
    property int  activeCount: DownloadManager.activeCount
    property int  totalCount: DownloadManager.totalCount
    property int  maxParallel: DownloadManager.maxParallel
    property var speedSamples: []

    Timer {
        interval: 500
        running: root.activeCount > 0
        repeat: true
        onTriggered: {
            const next = root.speedSamples.slice();
            next.push(DownloadManager.totalSpeed + Math.random() * 200000);
            if (next.length > 40) next.shift();
            root.speedSamples = next;
        }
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
                    text: "下载管理"
                    font.pixelSize: Theme.fontXxl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Text {
                    text: "· " + root.activeCount + " 进行中 / " + root.totalCount + " 总数"
                    color: Theme.textTertiary
                    font.pixelSize: Theme.fontLg
                }
                Item { Layout.fillWidth: true }
                MacButton {
                    text: "清空已完成"
                    variant: "ghost"
                    size: "sm"
                    onClicked: DownloadManager.clearCompleted()
                }
            }

            // KPI
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing
                GlassCard {
                    Layout.fillWidth: true
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 120
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 4
                        Text { text: "当前速度"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                        Text {
                            text: DownloadManager.humanSpeed(DownloadManager.totalSpeed)
                            color: Theme.textPrimary
                            font.pixelSize: 28
                            font.weight: Font.DemiBold
                        }
                        Sparkline {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 30
                            samples: root.speedSamples
                        }
                    }
                }
                GlassCard {
                    Layout.fillWidth: true
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 120
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 4
                        Text { text: "并发任务数"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                        Text {
                            text: root.maxParallel
                            color: Theme.textPrimary
                            font.pixelSize: 28
                            font.weight: Font.DemiBold
                        }
                        MacSlider {
                            Layout.fillWidth: true
                            from: 1; to: 16
                            value: root.maxParallel
                            onMoved: DownloadManager.maxParallel = Math.round(value)
                        }
                    }
                }
                GlassCard {
                    Layout.fillWidth: true
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 120
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 4
                        Text { text: "排队中"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                        Text {
                            text: Math.max(0, root.totalCount - root.activeCount)
                            color: Theme.textPrimary
                            font.pixelSize: 28
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: "下载以 8 段 HTTP Range 并发，单任务极速。"
                            color: Theme.textTertiary
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            // Mojang 官方版本（从 launchermeta.mojang.com 拉的清单）— 竖向
            GlassCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 300
                cornerRadius: Theme.radiusLg
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingLg
                    spacing: 8

                    RowLayout {
                        Text {
                            text: "Mojang 官方版本"
                            font.pixelSize: Theme.fontLg
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: MojangApi.busy ? "加载中..."
                                 : (MojangApi.versions ? "(" + MojangApi.versions.length + ")" : "(0)")
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                            leftPadding: 6
                        }
                        Item { Layout.fillWidth: true }
                        MacButton {
                            text: "刷新"
                            variant: "ghost"
                            size: "sm"
                            enabled: !MojangApi.busy
                            onClicked: MojangApi.refreshManifest()
                        }
                    }

                    ListView {
                        id: mojangList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        orientation: ListView.Vertical
                        spacing: 6
                        model: MojangApi.versions
                        delegate: GlassCard {
                            required property var modelData
                            width: mojangList.width
                            height: 64
                            cornerRadius: Theme.radius
                            interactive: true
                            onClicked: VersionManager.installVersion(modelData.id)
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 14
                                anchors.rightMargin: 14
                                spacing: 12
                                // 类型徽章
                                Rectangle {
                                    Layout.preferredWidth: 64
                                    Layout.preferredHeight: 22
                                    radius: 6
                                    color: modelData.type === "release" ? Theme.success
                                          : modelData.type === "snapshot" ? Theme.warning
                                          : Theme.textTertiary
                                    opacity: 0.18
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.type === "release" ? "正式版"
                                             : modelData.type === "snapshot" ? "快照版"
                                             : modelData.type
                                        color: modelData.type === "release" ? Theme.success
                                             : modelData.type === "snapshot" ? Theme.warning
                                             : Theme.textSecondary
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                    }
                                }
                                Text {
                                    text: modelData.id
                                    font.pixelSize: Theme.fontMd
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: modelData.releaseTime
                                          ? Qt.formatDate(modelData.releaseTime, "yyyy-MM-dd")
                                          : ""
                                    font.pixelSize: Theme.fontSm
                                    color: Theme.textTertiary
                                }
                                MacButton {
                                    text: "下载"
                                    variant: "tinted"
                                    size: "sm"
                                    onClicked: VersionManager.installVersion(modelData.id)
                                }
                            }
                        }
                    }
                }
            }

            // 任务列表
            GlassCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cornerRadius: Theme.radiusLg

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacing
                    spacing: 4
                    Text {
                        text: "下载队列"
                        color: Theme.textTertiary
                        font.pixelSize: Theme.fontSm
                        Layout.leftMargin: 8
                    }
                    ListView {
                        id: list
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.tasks
                        spacing: 6
                        delegate: GlassCard {
                            required property var modelData
                            width: list.width
                            implicitHeight: 72
                            cornerRadius: Theme.radius
                            tintOpacity: 0.45

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: Theme.spacing
                                spacing: Theme.spacing
                                ProgressRing {
                                    progress: modelData.totalBytes > 0
                                               ? modelData.receivedBytes / modelData.totalBytes
                                               : 0
                                    size: 36
                                    strokeWidth: 3.5
                                    ringColor: modelData.state === 4 ? Theme.success
                                              : modelData.state === 3 ? Theme.danger
                                              : modelData.state === 1 ? Theme.warning
                                              : Theme.accent
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.filename
                                        font.pixelSize: Theme.fontMd
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                        elide: Text.ElideMiddle
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: _statusText(modelData)
                                        font.pixelSize: Theme.fontSm
                                        color: modelData.state === 3 ? Theme.danger : Theme.textSecondary
                                    }
                                }
                                MacButton {
                                    visible: modelData.state === 0
                                    text: "暂停"
                                    variant: "ghost"
                                    size: "sm"
                                    onClicked: DownloadManager.pause(modelData.id)
                                }
                                MacButton {
                                    visible: modelData.state === 1
                                    text: "继续"
                                    variant: "tinted"
                                    size: "sm"
                                    onClicked: DownloadManager.resume(modelData.id)
                                }
                                MacButton {
                                    visible: modelData.state === 3
                                    text: "重试"
                                    variant: "tinted"
                                    size: "sm"
                                    onClicked: DownloadManager.retry(modelData.id)
                                }
                                MacButton {
                                    text: modelData.state === 4 ? "移除" : "取消"
                                    variant: "ghost"
                                    size: "sm"
                                    onClicked: DownloadManager.cancel(modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    function _statusText(m) {
        if (m.state === 4) return "已完成";
        if (m.state === 3) return "失败 · " + (m.errorString || "未知错误");
        if (m.state === 1) return "已暂停";
        if (m.state === 5) return "已取消";
        const pct = m.totalBytes > 0
                    ? Math.floor(100 * m.receivedBytes / m.totalBytes) : 0;
        return pct + "% · " + DownloadManager.humanSize(m.receivedBytes)
               + " / " + DownloadManager.humanSize(m.totalBytes);
    }
}
