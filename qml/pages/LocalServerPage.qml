import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import NovaCraftLauncher

GlassCard {
    id: root
    title: "本地服务端"
    subtitle: "在启动器同目录下 server/ 管理你的 MC 服务端（不创建 .minecraft）"

    function urlToPath(u) {
        var s = u.toString();
        if (s.startsWith("file:///")) return s.substring(8);
        if (s.startsWith("file://"))  return s.substring(5);
        return s;
    }

    // 服务端版本由 ServerController 自动从 Mojang 清单获取（serverVersions）
    Component.onCompleted: ServerController.fetchServerVersions()

    RowLayout {
        anchors.fill: parent
        spacing: 12

        // ---------- 左：实例列表 ----------
        Rectangle {
            Layout.preferredWidth: 218
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.surfaceCard
            border.color: Theme.border

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                MacButton {
                    Layout.fillWidth: true
                    text: "＋ 添加服务器"
                    onClicked: addDlg.open()
                }

                ListView {
                    id: instList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: ServerController.instances
                    delegate: Rectangle {
                        width: instList.width
                        height: 56
                        radius: Theme.radiusSm
                        color: modelData.id === ServerController.selectedId
                               ? Theme.accentSoft : Theme.surfaceCardAlt
                        border.color: modelData.id === ServerController.selectedId
                                     ? Theme.accent : Theme.border
                        border.width: modelData.id === ServerController.selectedId ? 1.5 : 1

                        MouseArea {
                            anchors.fill: parent
                            onClicked: ServerController.selectInstance(modelData.id)
                        }
                        Column {
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 2
                            Text {
                                text: modelData.name
                                color: Theme.textPrimary; font.pixelSize: 13; font.weight: Font.DemiBold
                            }
                            Text {
                                text: modelData.version + " · " +
                                      (modelData.coreType === "purpur" ? "Purpur(插件)" : "原版")
                                color: Theme.textTertiary; font.pixelSize: 10
                            }
                        }
                        Rectangle {
                            width: 8; height: 8; radius: 4
                            anchors.right: parent.right; anchors.rightMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            color: modelData.ready ? Theme.success : Theme.textTertiary
                        }
                        // 删除
                        Text {
                            text: "✕"
                            color: Theme.textTertiary
                            font.pixelSize: 11
                            anchors.right: parent.right; anchors.rightMargin: 28
                            anchors.verticalCenter: parent.verticalCenter
                            MouseArea {
                                anchors.fill: parent
                                onClicked: ServerController.removeInstance(modelData.id)
                            }
                        }
                    }
                }
            }
        }

        // ---------- 右：详情 / 插件 ----------
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            TabBar {
                id: tabBar
                Layout.fillWidth: true
                background: Rectangle { color: "transparent" }
                TabButton {
                    text: "服务端"
                    width: implicitWidth + 24
                    contentItem: Text {
                        text: parent.text; color: tabBar.currentIndex === 0 ? Theme.textPrimary : Theme.textTertiary
                        font.pixelSize: Theme.fontMd; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { color: "transparent" }
                }
                TabButton {
                    text: "插件市场"
                    width: implicitWidth + 24
                    contentItem: Text {
                        text: parent.text; color: tabBar.currentIndex === 1 ? Theme.textPrimary : Theme.textTertiary
                        font.pixelSize: Theme.fontMd; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { color: "transparent" }
                }
            }

            // ===== 服务端页 =====
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10
                visible: tabBar.currentIndex === 0

                // 未选实例提示
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    radius: Theme.radius
                    color: Theme.surfaceCard
                    border.color: Theme.border
                    visible: ServerController.selectedId === ""
                    Text {
                        anchors.centerIn: parent
                        text: "左侧点击「添加服务器」创建一个服务端"
                        color: Theme.textSecondary; font.pixelSize: 13
                    }
                }

                // 已选实例内容
                ColumnLayout {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    spacing: 10
                    visible: ServerController.selectedId !== ""

                    // 状态条
                    Rectangle {
                        Layout.fillWidth: true; height: 52; radius: Theme.radiusSm
                        color: ServerController.running ? Qt.rgba(52,199,89,0.14) : Theme.surfaceCard
                        border.color: ServerController.running ? Qt.rgba(52,199,89,0.45) : Theme.border
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 12; spacing: 10
                            Rectangle { width: 10; height: 10; radius: 5; color: ServerController.running ? Theme.success : Theme.textTertiary }
                            Text { text: ServerController.status; color: Theme.textPrimary; font.pixelSize: 13; font.weight: Font.DemiBold }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: ServerController.eulaAccepted ? "EULA 已同意" : "EULA 未同意"
                                color: ServerController.eulaAccepted ? Theme.success : Theme.warning; font.pixelSize: 11
                            }
                        }
                    }

                    // 配置
                    GridLayout {
                        Layout.fillWidth: true; columns: 2; columnSpacing: 12; rowSpacing: 8
                        Text { text: "版本";   color: Theme.textSecondary; font.pixelSize: 11 }
                        MacComboBox {
                            Layout.fillWidth: true
                            model: ServerController.serverVersions
                            currentIndex: Math.max(0, ServerController.serverVersions.indexOf(ServerController.serverVersion))
                            onCurrentIndexChanged: if (currentIndex >= 0) ServerController.serverVersion = model[currentIndex]
                        }
                        Text { text: "核心"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacComboBox {
                            Layout.fillWidth: true
                            model: ["vanilla","purpur"]
                            currentIndex: model.indexOf(ServerController.selectedCoreType || "vanilla")
                            onCurrentIndexChanged: if (currentIndex >= 0) ServerController.setCoreType(model[currentIndex])
                        }
                        Text { text: "端口"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacTextField {
                            Layout.fillWidth: true
                            text: ServerController.serverPort
                            onEditingFinished: ServerController.serverPort = parseInt(text) || 25565
                        }
                        Text { text: "最大玩家"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacTextField {
                            Layout.fillWidth: true
                            text: ServerController.maxPlayers
                            onEditingFinished: ServerController.maxPlayers = parseInt(text) || 20
                        }
                        Text { text: "游戏模式"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacComboBox {
                            Layout.fillWidth: true
                            model: ["survival","creative","adventure","spectator"]
                            currentIndex: model.indexOf(ServerController.gameMode)
                            onCurrentIndexChanged: if (currentIndex >= 0) ServerController.gameMode = model[currentIndex]
                        }
                        Text { text: "难度"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacComboBox {
                            Layout.fillWidth: true
                            model: ["peaceful","easy","normal","hard"]
                            currentIndex: model.indexOf(ServerController.difficulty)
                            onCurrentIndexChanged: if (currentIndex >= 0) ServerController.difficulty = model[currentIndex]
                        }
                        Text { text: "MOTD"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacTextField {
                            Layout.fillWidth: true
                            text: ServerController.motd
                            onEditingFinished: ServerController.motd = text
                        }
                        Text { text: "PVP"; color: Theme.textSecondary; font.pixelSize: 11 }
                        MacToggle { checked: ServerController.pvp; onCheckedChanged: ServerController.pvp = checked }
                    }

                    // 储存目录
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        Text { text: "目录"; color: Theme.textSecondary; font.pixelSize: 11 }
                        Rectangle {
                            Layout.fillWidth: true; height: 30; radius: Theme.radiusSm
                            color: Theme.surfaceCard; border.color: Theme.border
                            Text {
                                text: ServerController.selectedDir; color: Theme.textPrimary
                                font.pixelSize: 10; font.family: "Consolas, monospace"
                                elide: Text.ElideMiddle; anchors.fill: parent; anchors.margins: 8; verticalAlignment: Text.AlignVCenter
                            }
                        }
                        MacButton { text: "浏览"; onClicked: folderDlg.open() }
                    }

                    // 操作
                    RowLayout { spacing: 8
                        MacButton { text: "下载核心"; variant: "tinted"; enabled: !ServerController.selectedReady && !ServerController.running; onClicked: ServerController.downloadCore() }
                        MacButton { text: "同意 EULA"; variant: "tinted"; enabled: !ServerController.eulaAccepted; onClicked: ServerController.acceptEula() }
                        MacButton { text: "启动"; enabled: !ServerController.running; onClicked: ServerController.start() }
                        MacButton { text: "停止"; variant: "danger"; enabled: ServerController.running; onClicked: ServerController.stop() }
                    }

                    // 命令
                    RowLayout { spacing: 8; Layout.fillWidth: true
                        MacTextField {
                            id: cmdInput; Layout.fillWidth: true
                            placeholder: "向服务端发送命令，如：op Steve"
                            onAccepted: { ServerController.sendCommand(text); text = "" }
                        }
                        MacButton { text: "发送"; variant: "tinted"; onClicked: { ServerController.sendCommand(cmdInput.text); cmdInput.text = "" } }
                    }

                    // 日志
                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true; radius: Theme.radiusSm
                        color: Qt.rgba(20, 20, 26, 0.06); border.color: Theme.border
                        ListView {
                            anchors.fill: parent; anchors.margins: 8
                            model: ServerController.logLines; clip: true
                            delegate: Text {
                                text: modelData; color: Theme.textSecondary
                                font.pixelSize: 10; font.family: "Consolas, monospace"; wrapMode: Text.NoWrap
                            }
                        }
                    }
                }
            }

            // ===== 插件市场页 =====
            ColumnLayout {
                Layout.fillWidth: true; Layout.fillHeight: true
                spacing: 10
                visible: tabBar.currentIndex === 1

                Text {
                    text: ServerController.selectedId === ""
                          ? "请先在「服务端」页创建一个服务端"
                          : (ServerController.selectedCoreType === "vanilla"
                             ? "提示：原版核心不加载插件，建议用 Purpur 核心"
                             : "插件将安装到该服务端 plugins/ 目录")
                    color: Theme.textSecondary; font.pixelSize: 11
                }

                RowLayout { spacing: 8; Layout.fillWidth: true
                    MacTextField {
                        id: pluginQuery; Layout.fillWidth: true
                        placeholder: "搜索插件，如：EssentialsX / LuckPerms"
                        onAccepted: doSearch()
                    }
                    MacButton { text: "搜索"; variant: "tinted"; onClicked: doSearch() }
                    BusyIndicator { running: PluginMarket.busy; height: 22; width: 22 }
                }

                function doSearch() {
                    if (ServerController.selectedId === "") return;
                    var ct = ServerController.selectedCoreType;
                    PluginMarket.loader = (ct === "purpur") ? "purpur"
                                        : (ct === "fabric") ? "fabric" : "paper";
                    PluginMarket.version = ServerController.selectedVersion;
                    PluginMarket.search(pluginQuery.text);
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 8
                    model: PluginMarket.results
                    delegate: Rectangle {
                        width: ListView.view.width; height: 64; radius: Theme.radiusSm
                        color: Theme.surfaceCardAlt; border.color: Theme.border
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 8; spacing: 10
                            Rectangle {
                                width: 40; height: 40; radius: Theme.radiusXs; color: Theme.surfaceSunken
                                Image {
                                    anchors.fill: parent; anchors.margins: 4
                                    source: modelData.iconUrl; fillMode: Image.PreserveAspectFit
                                    cache: true
                                }
                            }
                            Column { Layout.fillWidth: true; spacing: 2
                                Text { text: modelData.title; color: Theme.textPrimary; font.pixelSize: 13; font.weight: Font.DemiBold; elide: Text.ElideRight; width: parent.width }
                                Text { text: modelData.description; color: Theme.textTertiary; font.pixelSize: 10; elide: Text.ElideRight; width: parent.width; maximumLineCount: 1 }
                                Text { text: "下载 " + modelData.downloads; color: Theme.textTertiary; font.pixelSize: 9 }
                            }
                            MacButton {
                                text: "安装"
                                variant: "tinted"
                                enabled: ServerController.selectedId !== ""
                                onClicked: PluginMarket.install(modelData.slug, modelData.title, ServerController.selectedId)
                            }
                        }
                    }
                }
            }
        }
    }

    // 选择储存目录
    FolderDialog {
        id: folderDlg
        title: "选择服务端储存目录"
        onAccepted: ServerController.setInstanceDir(ServerController.selectedId, urlToPath(selectedFolder))
    }

    // 添加服务器弹窗
    Popup {
        id: addDlg
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        width: 360
        padding: 18
        // 弹窗背景：跟随 popup 自动铺满，覆盖所有内容
        background: Rectangle {
            radius: Theme.radiusLg
            color: Theme.surfaceRaised
            border.color: Theme.border
            border.width: 1
        }
        // 模态遮罩：盖住后面的按钮/输入框，避免“背景没覆盖”的观感
        Overlay.modal: Rectangle { color: "rgba(8, 10, 20, 0.45)" }
        contentItem: ScrollView {
            contentWidth: width
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                spacing: 10
                width: addDlg.width - addDlg.padding * 2
                Text { text: "添加服务器"; color: Theme.textPrimary; font.pixelSize: 15; font.weight: Font.DemiBold }
                Text { text: "名称"; color: Theme.textSecondary; font.pixelSize: 11 }
                MacTextField { id: newName; placeholder: "我的服务器"; Layout.fillWidth: true }
                Text { text: "版本"; color: Theme.textSecondary; font.pixelSize: 11 }
                MacComboBox { id: newVer; model: ServerController.serverVersions; currentIndex: Math.max(0, ServerController.serverVersions.indexOf("1.20.4")) }
                Text { text: "核心"; color: Theme.textSecondary; font.pixelSize: 11 }
                MacComboBox { id: newCore; model: ["vanilla","purpur"]; currentIndex: 1 }
                Item { Layout.fillHeight: true; Layout.minimumHeight: 4 }
                RowLayout { Layout.fillWidth: true; spacing: 8
                    Item { Layout.fillWidth: true }
                    MacButton { text: "取消"; variant: "ghost"; onClicked: addDlg.close() }
                    MacButton {
                        text: "创建"
                        onClicked: {
                            var nm = newName.text.trim();
                            if (nm === "") nm = newVer.currentText + " 服务器";
                            ServerController.addInstance(nm, newVer.currentText, newCore.currentText);
                            addDlg.close();
                        }
                    }
                }
            }
        }
    }
}
