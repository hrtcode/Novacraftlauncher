import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 整合包：一键安装 CurseForge / Modrinth 整合包
Item {
    id: root
    anchors.fill: parent
    property string currentVersion: VersionManager.currentVersionId || "1.20.1"

    Component.onCompleted: {
        ModpackManager.searchFeatured();
    }

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacingXl
            spacing: Theme.spacingMd

            // 标题行：左标题 + 右搜索（避免和 TitleBar 居中标题重复）
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingMd

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        text: "Modrinth 精选整合包"
                        font.pixelSize: Theme.fontXl
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }
                    Text {
                        text: "一键安装到独立游戏目录，Mod/配置/材质全自动。"
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSm
                    }
                }

                // 搜索框
                Rectangle {
                    Layout.preferredWidth: 240
                    Layout.preferredHeight: 36
                    radius: 18
                    color: Qt.rgba(1, 1, 1, 0.7)
                    border.width: 1
                    border.color: Qt.rgba(0, 0, 0, 0.08)

                    TextField {
                        id: searchField
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        background: Item {}
                        placeholderText: "搜索整合包…"
                        placeholderTextColor: Theme.textTertiary
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontSm
                        verticalAlignment: TextInput.AlignVCenter
                        onAccepted: ModpackManager.searchFeatured()  // 占位
                        Keys.onEscapePressed: searchField.text = ""
                    }
                }
            }

            // 分类 chips（用 Rectangle 替代 GlassCard，避免 contentItem 16px padding 把文字顶偏）
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: ["精选", "冒险", "科技", "魔法", "生存", "多人", "小型", "大型"]
                    delegate: Rectangle {
                        required property string modelData
                        property bool hovered: chipMA.containsMouse
                        Layout.preferredHeight: 30
                        Layout.preferredWidth: chipText.implicitWidth + 24
                        radius: 15
                        color: hovered ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.7)
                        border.width: 1
                        border.color: Qt.rgba(0, 0, 0, 0.08)
                        Behavior on color { ColorAnimation { duration: Theme.durFast } }

                        Text {
                            id: chipText
                            anchors.centerIn: parent
                            text: modelData
                            color: Theme.textSecondary
                            font.pixelSize: Theme.fontSm
                            font.weight: Font.Medium
                        }
                        MouseArea {
                            id: chipMA
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: window.showToast("已切换到分类: " + modelData)
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            // 整合包网格
            GlassCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cornerRadius: Theme.radiusLg

                GridView {
                    anchors.fill: parent
                    anchors.margins: Theme.spacing
                    cellWidth: 280
                    cellHeight: 220
                    clip: true
                    model: ModpackManager.modpacks

                    delegate: GlassCard {
                        required property var modelData
                        width: GridView.view.cellWidth - 12
                        height: GridView.view.cellHeight - 12
                        cornerRadius: Theme.radiusLg
                        tintOpacity: 0.45
                        interactive: true
                        onClicked: ModpackManager.install(modelData.id, modelData.title)

                        // 大色块作为封面
                        Rectangle {
                            id: cover
                            anchors.top: parent.top
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: 110
                            radius: Theme.radius
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: modelData.color1 }
                                GradientStop { position: 1.0; color: modelData.color2 }
                            }
                            Text {
                                anchors.centerIn: parent
                                text: modelData.title.charAt(0)
                                color: "white"
                                font.pixelSize: 42
                                font.weight: Font.Black
                                opacity: 0.7
                            }
                        }
                        ColumnLayout {
                            anchors.top: cover.bottom
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 12
                            spacing: 2
                            Text {
                                text: modelData.title
                                font.pixelSize: Theme.fontMd
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "by " + modelData.author
                                font.pixelSize: 11
                                color: Theme.textTertiary
                            }
                            Item { Layout.fillHeight: true }
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: ModpackManager.humanDownloads(modelData.downloads) + " ↓"
                                    color: Theme.textTertiary
                                    font.pixelSize: 10
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: modelData.installs + " 整合中"
                                    color: Theme.textTertiary
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
