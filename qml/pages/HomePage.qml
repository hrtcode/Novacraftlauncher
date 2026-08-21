import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NovaCraftLauncher

// 主页：欢迎、启动、版本选择、最近记录
Item {
    id: root
    anchors.fill: parent   // Loader 加载的 item 必须自己设置 anchor，否则 size=0

    property var versions: VersionManager.installed
    property var availableVersions: VersionManager.available
    property string currentVersionId: VersionManager.currentVersionId
    property string playerName: AccountManager.currentUsername || "玩家"
    property int    progress: LauncherManager.progress
    property string statusText: LauncherManager.statusMessage
    property bool   launching: LauncherManager.gameRunning
    property string lastLaunch: LauncherManager.lastLaunch

    signal installRequested(string versionId)
    signal navigateTo(string page)

    Item {
        id: content
        anchors.fill: parent

        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: parent.width
                spacing: Theme.spacingXl

                // Hero
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.topMargin: Theme.spacingLg

                    GlassCard {
                        anchors.fill: parent
                        cornerRadius: Theme.radius2xl
                        tintOpacity: 0.55

                        // 装饰渐变
                        Rectangle {
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: parent.width * 0.5
                            radius: Theme.radius2xl
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: "transparent" }
                                GradientStop { position: 1.0; color: Qt.rgba(10/255, 132/255, 1, 0.35) }
                            }
                            clip: true
                        }

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            anchors.margins: Theme.spacingXl
                            spacing: 6
                            width: parent.width * 0.6

                            Text {
                                text: "欢迎回来, " + root.playerName
                                font.pixelSize: Theme.fontDisplay
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Text {
                                text: "准备好进入新的世界了吗？"
                                font.pixelSize: Theme.fontLg
                                color: Theme.textSecondary
                            }

                            RowLayout {
                                Layout.topMargin: Theme.spacing
                                spacing: Theme.spacing
                                StatusBadge {
                                    kind: root.launching ? "launching"
                                          : (root.progress > 0 && root.progress < 100 ? "downloading" : "ready")
                                    text: root.launching ? "启动中"
                                          : (root.progress > 0 && root.progress < 100 ? "下载中 " + root.progress + "%" : "准备就绪")
                                }
                                Text {
                                    text: root.statusText
                                    color: Theme.textSecondary
                                    font.pixelSize: Theme.fontSm
                                }
                            }

                            Item { Layout.fillHeight: true }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing
                                MacButton {
                                    text: root.launching ? "启动中" : "启动游戏"
                                    variant: "filled"
                                    size: "lg"
                                    iconSource: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/play.svg"
                                    loading: root.launching
                                    onClicked: LauncherManager.launch()
                                }
                                MacButton {
                                    text: "停止"
                                    variant: "ghost"
                                    size: "lg"
                                    enabled: root.launching
                                    onClicked: LauncherManager.stop()
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    visible: root.lastLaunch !== ""
                                    text: "上次启动: " + root.lastLaunch
                                    color: Theme.textTertiary
                                    font.pixelSize: Theme.fontSm
                                }
                            }
                        }
                    }
                }

                // 当前版本
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 100

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: Theme.spacingLg

                        Rectangle {
                            width: 56; height: 56
                            radius: 14
                            color: _versionColor()
                            Text {
                                anchors.centerIn: parent
                                text: _versionLetter()
                                color: "white"
                                font.pixelSize: 22
                                font.weight: Font.Black
                            }
                        }
                        ColumnLayout {
                            spacing: 2
                            Text {
                                text: "当前版本"
                                color: Theme.textTertiary
                                font.pixelSize: Theme.fontSm
                            }
                            Text {
                                text: root.currentVersionId || "请先选择一个版本"
                                color: Theme.textPrimary
                                font.pixelSize: Theme.fontXl
                                font.weight: Font.DemiBold
                            }
                            Text {
                                text: _versionSubtitle()
                                color: Theme.textSecondary
                                font.pixelSize: Theme.fontSm
                            }
                        }
                        Item { Layout.fillWidth: true }
                        MacComboBox {
                            id: versionBox
                            model: root.versions.map(function(v) { return v.id; })
                            currentIndex: Math.max(0, root.versions.findIndex(function(v) { return v.id === root.currentVersionId; }))
                            onCurrentIndexChanged: VersionManager.currentVersionId = root.versions[currentIndex] ? root.versions[currentIndex].id : ""
                        }
                        MacButton {
                            text: "下载更多"
                            variant: "tinted"
                            onClicked: root.navigateTo("resources")
                        }
                    }
                }

                // 我的版本（只显示已下载，没装的不显示）
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    spacing: Theme.spacing

                    RowLayout {
                        Text {
                            text: "我的版本"
                            font.pixelSize: Theme.fontXl
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "(" + root.versions.length + ")"
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontMd
                            leftPadding: 6
                        }
                        Item { Layout.fillWidth: true }
                        MacButton {
                            text: "下载新版本"
                            variant: "ghost"
                            size: "sm"
                            onClicked: root.navigateTo("resources")
                        }
                    }

                    // 没有已下载版本的引导
                    Rectangle {
                        visible: root.versions.length === 0
                        Layout.fillWidth: true
                        height: 100
                        radius: Theme.radiusLg
                        color: Qt.rgba(0, 0, 0, 0.04)
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: Theme.spacingLg
                            spacing: Theme.spacingLg
                            Text { text: "馃幃"; font.pixelSize: 32 }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: "还没有下载任何版本"
                                    font.pixelSize: Theme.fontLg
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Text {
                                    text: "去下载管理找一个你喜欢的版本开始"
                                    font.pixelSize: Theme.fontSm
                                    color: Theme.textSecondary
                                }
                            }
                            MacButton {
                                text: "去下载"
                                variant: "filled"
                                onClicked: root.navigateTo("resources")
                            }
                        }
                    }

                    Flow {
                        Layout.fillWidth: true
                        visible: root.versions.length > 0
                        spacing: Theme.spacing
                        Repeater {
                            model: root.versions
                            delegate: GlassCard {
                                required property var modelData
                                width: 240
                                height: 100
                                cornerRadius: Theme.radius
                                tintOpacity: modelData.id === root.currentVersionId ? 0.65 : 0.40
                                selected: modelData.id === root.currentVersionId
                                interactive: true
                                onClicked: VersionManager.currentVersionId = modelData.id

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: Theme.spacing
                                    spacing: Theme.spacing
                                    Rectangle {
                                        width: 40; height: 40; radius: 10
                                        color: modelData.icon
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.type.charAt(0).toUpperCase()
                                            color: "white"
                                            font.weight: Font.DemiBold
                                            font.pixelSize: 16
                                        }
                                    }
                                    ColumnLayout {
                                        spacing: 2
                                        Layout.fillWidth: true
                                        Text {
                                            text: modelData.id
                                            font.pixelSize: Theme.fontMd
                                            font.weight: Font.DemiBold
                                            color: Theme.textPrimary
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                        Text {
                                            text: _typeLabel(modelData.type) + " 路 " + DownloadManager.humanSize(modelData.sizeBytes)
                                            font.pixelSize: Theme.fontSm
                                            color: Theme.textSecondary
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 启动日志
                GlassCard {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingXl
                    Layout.rightMargin: Theme.spacingXl
                    Layout.bottomMargin: Theme.spacingXl
                    cornerRadius: Theme.radiusLg
                    implicitHeight: 180

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingLg
                        spacing: 6
                        Text {
                            text: "启动日志"
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: LauncherManager.recentLogs
                            verticalLayoutDirection: ListView.BottomToTop
                            delegate: Text {
                                text: modelData
                                color: Theme.textSecondary
                                font.pixelSize: 11
                                font.family: "Consolas, Menlo, monospace"
                            }
                        }
                    }
                }
            }
        }
    }

    function _versionColor() {
        if (!root.currentVersionId) return Theme.accent;
        if (root.currentVersionId.indexOf("fabric") >= 0) return Theme.purple;
        if (root.currentVersionId.indexOf("forge") >= 0) return Theme.danger;
        if (root.currentVersionId.indexOf("snapshot") >= 0) return Theme.warning;
        return Theme.accent;
    }
    function _versionLetter() {
        if (!root.currentVersionId) return "M";
        return root.currentVersionId.charAt(0).toUpperCase();
    }
    function _versionSubtitle() {
        const v = root.versions.find(function(v) { return v.id === root.currentVersionId; });
        if (!v) return "原版 · 最新";
        return _typeLabel(v.type) + " 路 " + DownloadManager.humanSize(v.sizeBytes);
    }
    function _typeLabel(t) {
        if (t === "release")  return "正式版";
        if (t === "snapshot") return "快照版";
        if (t === "fabric")   return "Fabric";
        if (t === "forge")    return "Forge";
        if (t === "quilt")    return "Quilt";
        return t;
    }
}
