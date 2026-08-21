import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 模组浏览（保留为旧版入口，新版在「资源中心」）
Item {
    id: root
    anchors.fill: parent
    property string currentVersionId: VersionManager.currentVersionId || "1.20.1"
    property bool busy: ModManager.busy

    Component.onCompleted: {
        const mc = root.currentVersionId.split("-")[0];
        ModManager.search("", mc, "fabric");
    }

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacingXl
            spacing: Theme.spacingLg

            GlassCard {
                Layout.fillWidth: true
                cornerRadius: Theme.radiusXl
                tintOpacity: 0.55
                implicitHeight: 80
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingLg
                    spacing: Theme.spacingLg
                    ColumnLayout {
                        spacing: 2
                        Text {
                            text: "模组"
                            font.pixelSize: Theme.fontXxl
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                        Text {
                            text: "Modrinth 上百万个 Mod 供你挑选"
                            color: Theme.textSecondary
                            font.pixelSize: Theme.fontMd
                        }
                    }
                    Item { Layout.fillWidth: true }
                    MacButton {
                        text: "资源中心"
                        variant: "tinted"
                        onClicked: window.currentPage = "resources"
                    }
                }
            }

            MacTextField {
                id: searchField
                Layout.fillWidth: true
                fieldHeight: 40
                placeholder: "搜索 Modrinth 上的 Mod..."
                onAccepted: {
                    const q = searchField.text.trim();
                    const mc = root.currentVersionId.split("-")[0];
                    const loader = root.currentVersionId.indexOf("forge") >= 0 ? "forge"
                                 : root.currentVersionId.indexOf("quilt") >= 0 ? "quilt" : "fabric";
                    ModManager.search(q, mc, loader);
                }
            }

            GlassCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cornerRadius: Theme.radiusLg

                // 状态条（busy / 数量）
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    spacing: 8
                    Text {
                        text: root.busy ? "搜索中..." : (ModManager.mods.length + " 个结果")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSm
                    }
                    Item { Layout.fillWidth: true }
                }

                GridView {
                    anchors.fill: parent
                    anchors.topMargin: 32
                    cellWidth: 260
                    cellHeight: 180
                    clip: true
                    model: ModManager.mods
                    delegate: GlassCard {
                        required property var modelData
                        width: GridView.view.cellWidth - 8
                        height: GridView.view.cellHeight - 8
                        cornerRadius: Theme.radius
                        tintOpacity: 0.40
                        interactive: true
                        onClicked: {
                            const mc = root.currentVersionId.split("-")[0];
                            const loader = root.currentVersionId.indexOf("forge") >= 0 ? "forge"
                                         : root.currentVersionId.indexOf("quilt") >= 0 ? "quilt" : "fabric";
                            const dir = AppDataDir + "/versions/" + root.currentVersionId + "/mods";
                            ModManager.installMod(modelData.id, mc, loader, dir);
                            window.showToast("已加入下载：" + modelData.title);
                        }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4
                            Text {
                                text: modelData.title
                                font.pixelSize: Theme.fontMd
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.description
                                font.pixelSize: 11
                                color: Theme.textSecondary
                                wrapMode: Text.WordWrap
                                elide: Text.ElideRight
                                maximumLineCount: 3
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: ModManager.humanDownloads(modelData.downloads) + " 下载"
                                    color: Theme.textTertiary
                                    font.pixelSize: 10
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: "点击安装"
                                    color: Theme.accent
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
