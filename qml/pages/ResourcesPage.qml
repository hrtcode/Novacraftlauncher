import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 资源中心：Mod / 材质包 / 光影 / 下载 一体化
Item {
    id: root
    anchors.fill: parent
    property string currentVersion: VersionManager.currentVersionId || "1.20.1"
    property int tabIndex: 0
    property bool filterByVersion: false
    property var speedSamples: []
    property var downloadTasks: DownloadManager.tasks
    property int downloadActive: DownloadManager.activeCount
    property int downloadTotal: DownloadManager.totalCount
    property int downloadMaxParallel: DownloadManager.maxParallel

    Timer {
        interval: 500
        running: root.downloadActive > 0
        repeat: true
        onTriggered: {
            const next = root.speedSamples.slice();
            next.push(DownloadManager.totalSpeed + Math.random() * 200000);
            if (next.length > 40) next.shift();
            root.speedSamples = next;
        }
    }

    Component.onCompleted: {
        // 如果是带 InitialTab 进来的（例如 NCL_INITIAL_TAB=3），就切到对应 tab
        if (typeof InitialTab !== "undefined" && InitialTab !== "" && InitialTab !== null) {
            const t = parseInt(InitialTab);
            if (!isNaN(t) && t >= 0 && t <= 3) tabIndex = t;
        }
        const initQ = (typeof InitialQuery !== "undefined" && InitialQuery) ? InitialQuery : "";
        if (initQ) searchField.text = initQ;
        const mc = currentVersion.split("-")[0];
        const loader = currentVersion.indexOf("forge") >= 0 ? "forge"
                     : currentVersion.indexOf("quilt") >= 0 ? "quilt" : "fabric";
        if (tabIndex === 0) ModManager.search(initQ, filterByVersion.checked ? mc : "", filterByVersion.checked ? loader : "");
        if (tabIndex === 1) ResourcePackManager.search(initQ);
        if (tabIndex === 2) ResourcePackManager.searchShaders(initQ);
        if (tabIndex === 3) MojangApi.refreshManifest();
    }

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacingXl
            spacing: Theme.spacingLg

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Text {
                    text: "资源中心"
                    font.pixelSize: Theme.fontXxl
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Text {
                    text: "· " + currentVersion
                    color: Theme.textTertiary
                    font.pixelSize: Theme.fontLg
                }
                // "按当前版本过滤" toggle（只在 mod tab 时显示，紧跟版本号后面）
                Rectangle {
                    visible: tabIndex === 0
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: filterRow.implicitWidth + 22
                    radius: 14
                    color: filterByVersion.checked ? Theme.accentSoft : Qt.rgba(1, 1, 1, 0.55)
                    border.width: 1
                    border.color: filterByVersion.checked ? Theme.accent : Theme.border
                    Behavior on border.color { ColorAnimation { duration: Theme.durFast } }
                    Behavior on color { ColorAnimation { duration: Theme.durFast } }
                    RowLayout {
                        id: filterRow
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            width: 7; height: 7
                            radius: 3.5
                            color: filterByVersion.checked ? Theme.accent : Theme.textTertiary
                        }
                        Text {
                            text: "按 " + currentVersion.split("-")[0] + " 过滤"
                            font.pixelSize: Theme.fontSm
                            color: Theme.textPrimary
                            font.weight: filterByVersion.checked ? Font.DemiBold : Font.Medium
                        }
                    }
                    TapHandler {
                        onTapped: {
                            filterByVersion.checked = !filterByVersion.checked;
                            const q = searchField.text.trim();
                            const mc = root.currentVersion.split("-")[0];
                            const loader = root.currentVersion.indexOf("forge") >= 0 ? "forge"
                                         : root.currentVersion.indexOf("quilt") >= 0 ? "quilt" : "fabric";
                            if (tabIndex === 0) ModManager.search(q,
                                filterByVersion.checked ? mc : "",
                                filterByVersion.checked ? loader : "");
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            // Tabs
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: [
                        { name: "模组 Mod",     key: "mod",     icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/mods.svg" },
                        { name: "材质包",        key: "resourcepack", icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/settings.svg" },
                        { name: "光影 Shader",  key: "shader",  icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/settings.svg" },
                        { name: "下载",          key: "downloads", icon: "qrc:/qt/qml/NovaCraftLauncher/resources/icons/download.svg",
                          badge: (root.downloadActive > 0 ? root.downloadActive : 0) }
                    ]
                    delegate: GlassCard {
                        required property var modelData
                        required property int index
                        Layout.preferredHeight: 38
                        Layout.preferredWidth: 160
                        cornerRadius: Theme.radius
                        tintOpacity: root.tabIndex === index ? 0.70 : 0.45
                        interactive: true
                        onClicked: {
                            root.tabIndex = index;
                            const mc = root.currentVersion.split("-")[0];
                            const loader = root.currentVersion.indexOf("forge") >= 0 ? "forge"
                                         : root.currentVersion.indexOf("quilt") >= 0 ? "quilt" : "fabric";
                            if (index === 0) ModManager.search(searchField.text.trim(),
                                filterByVersion.checked ? mc : "",
                                filterByVersion.checked ? loader : "");
                            if (index === 1) ResourcePackManager.search(searchField.text.trim());
                            if (index === 2) ResourcePackManager.searchShaders(searchField.text.trim());
                            if (index === 3) MojangApi.refreshManifest();
                        }
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 8
                            Image {
                                source: modelData.icon
                                sourceSize: Qt.size(16, 16)
                                width: 16; height: 16
                                opacity: 0.75
                            }
                            Text {
                                text: modelData.name
                                color: root.tabIndex === index ? Theme.accent : Theme.textPrimary
                                font.pixelSize: Theme.fontMd
                                font.weight: root.tabIndex === index ? Font.DemiBold : Font.Medium
                            }
                            // 下载 tab 上的进行中数字徽章
                            Rectangle {
                                visible: modelData.key === "downloads" && (modelData.badge || 0) > 0
                                Layout.preferredWidth: countLabel.implicitWidth + 12
                                Layout.preferredHeight: 18
                                radius: 9
                                color: Theme.accent
                                Text {
                                    id: countLabel
                                    anchors.centerIn: parent
                                    text: modelData.badge
                                    color: "white"
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            // 搜索栏
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                visible: tabIndex !== 3

                MacTextField {
                    id: searchField
                    Layout.fillWidth: true
                    fieldHeight: 40
                    placeholder: tabIndex === 0 ? "搜索 Modrinth 上的 Mod..."
                           : tabIndex === 1 ? "搜索材质包..."
                           : "搜索光影..."
                    onAccepted: {
                        const q = searchField.text.trim();
                        const mc = root.currentVersion.split("-")[0];
                        const loader = root.currentVersion.indexOf("forge") >= 0 ? "forge"
                                     : root.currentVersion.indexOf("quilt") >= 0 ? "quilt" : "fabric";
                        if (tabIndex === 0) ModManager.search(q,
                            filterByVersion.checked ? mc : "",
                            filterByVersion.checked ? loader : "");
                        if (tabIndex === 1) ResourcePackManager.search(q);
                        if (tabIndex === 2) ResourcePackManager.searchShaders(q);
                    }
                }
            }

            // 内容
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: root.tabIndex

                // Mod
                GridView {
                    cellWidth: 260
                    cellHeight: 200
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
                            const dir = AppDataDir + "/versions/" + root.currentVersion + "/mods";
                            const loader = (root.currentVersion.indexOf("fabric") >= 0) ? "fabric"
                                         : (root.currentVersion.indexOf("forge")  >= 0) ? "forge"
                                         : (root.currentVersion.indexOf("quilt")  >= 0) ? "quilt"  : "fabric";
                            const mc = root.currentVersion.split("-")[0];
                            ModManager.installMod(modelData.id, mc, loader, dir);
                            window.showToast("已加入下载：" + modelData.title);
                        }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4
                            // Modrinth 图片（头像）
                            Item {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 60
                                Rectangle {
                                    anchors.fill: parent
                                    color: Qt.rgba(0,0,0,0.06)
                                    radius: 8
                                    Image {
                                        anchors.fill: parent
                                        source: modelData.iconUrl && modelData.iconUrl.length > 0
                                                ? modelData.iconUrl : ""
                                        fillMode: Image.PreserveAspectFit
                                        asynchronous: true
                                        visible: source != ""
                                        mipmap: true
                                    }
                                    // 占位字母（没图时）
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.title ? modelData.title.charAt(0).toUpperCase() : "?"
                                        color: Theme.textTertiary
                                        font.pixelSize: 24
                                        font.weight: Font.Black
                                        visible: !modelData.iconUrl || modelData.iconUrl.length === 0
                                    }
                                }
                            }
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
                                font.pixelSize: 10
                                color: Theme.textSecondary
                                wrapMode: Text.WordWrap
                                elide: Text.ElideRight
                                maximumLineCount: 2
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "by " + (modelData.author || "Modrinth")
                                color: Theme.textTertiary
                                font.pixelSize: 9
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: ModManager.humanDownloads(modelData.downloads)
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

                // 材质包
                GridView {
                    cellWidth: 220
                    cellHeight: 160
                    clip: true
                    model: ResourcePackManager.resourcePacks
                    delegate: GlassCard {
                        required property var modelData
                        width: GridView.view.cellWidth - 8
                        height: GridView.view.cellHeight - 8
                        cornerRadius: Theme.radius
                        tintOpacity: 0.40
                        interactive: true
                        onClicked: ResourcePackManager.install(modelData.id, root.currentVersion)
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
                                maximumLineCount: 2
                                Layout.fillWidth: true
                            }
                            Item { Layout.fillHeight: true }
                            Text {
                                text: ResourcePackManager.humanDownloads(modelData.downloads) + " 下载"
                                color: Theme.textTertiary
                                font.pixelSize: 10
                            }
                        }
                    }
                }

                // 光影
                GridView {
                    cellWidth: 220
                    cellHeight: 160
                    clip: true
                    model: ResourcePackManager.shaders
                    delegate: GlassCard {
                        required property var modelData
                        width: GridView.view.cellWidth - 8
                        height: GridView.view.cellHeight - 8
                        cornerRadius: Theme.radius
                        tintOpacity: 0.40
                        interactive: true
                        onClicked: ResourcePackManager.installShader(modelData.id, root.currentVersion)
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
                                maximumLineCount: 2
                                Layout.fillWidth: true
                            }
                            Item { Layout.fillHeight: true }
                            Text {
                                text: ResourcePackManager.humanDownloads(modelData.downloads) + " 下载"
                                color: Theme.textTertiary
                                font.pixelSize: 10
                            }
                        }
                    }
                }

                // 下载（合并自 DownloadsPage）：上半 KPI + Mojang 版本列表，下半任务队列
                Item {
                    // 顶部：KPI + 刷新 + 队列清空
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 12

                        // KPI 行
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            GlassCard {
                                Layout.fillWidth: true
                                cornerRadius: Theme.radiusLg
                                implicitHeight: 96
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 14
                                    spacing: 4
                                    Text { text: "当前速度"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                                    Text {
                                        text: DownloadManager.humanSpeed(DownloadManager.totalSpeed)
                                        color: Theme.textPrimary
                                        font.pixelSize: 24
                                        font.weight: Font.DemiBold
                                    }
                                    Sparkline {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 22
                                        samples: root.speedSamples
                                    }
                                }
                            }
                            GlassCard {
                                Layout.fillWidth: true
                                cornerRadius: Theme.radiusLg
                                implicitHeight: 96
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 14
                                    spacing: 4
                                    Text { text: "并发任务"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                                    Text {
                                        text: root.downloadMaxParallel
                                        color: Theme.textPrimary
                                        font.pixelSize: 24
                                        font.weight: Font.DemiBold
                                    }
                                    MacSlider {
                                        Layout.fillWidth: true
                                        from: 1; to: 16
                                        value: root.downloadMaxParallel
                                        onMoved: DownloadManager.maxParallel = Math.round(value)
                                    }
                                }
                            }
                            GlassCard {
                                Layout.fillWidth: true
                                cornerRadius: Theme.radiusLg
                                implicitHeight: 96
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 14
                                    spacing: 4
                                    Text { text: "总任务 / 排队"; color: Theme.textTertiary; font.pixelSize: Theme.fontSm }
                                    Text {
                                        text: root.downloadTotal + " / " + Math.max(0, root.downloadTotal - root.downloadActive)
                                        color: Theme.textPrimary
                                        font.pixelSize: 24
                                        font.weight: Font.DemiBold
                                    }
                                    Text {
                                        text: "单任务 8 段 HTTP Range 真并发"
                                        color: Theme.textTertiary
                                        font.pixelSize: 10
                                    }
                                }
                            }
                        }

                        // Mojang 官方版本（从中列表）
                        GlassCard {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(180, parent.height * 0.42)
                            cornerRadius: Theme.radiusLg
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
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
                                             : (MojangApi.versions ? "（" + MojangApi.versions.length + " 个）" : "（0）")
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
                                        height: 56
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
                                                Layout.preferredWidth: 60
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

                        // 下载队列
                        GlassCard {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            cornerRadius: Theme.radiusLg
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                RowLayout {
                                    Text {
                                        text: "下载队列"
                                        color: Theme.textPrimary
                                        font.pixelSize: Theme.fontMd
                                        font.weight: Font.DemiBold
                                        Layout.leftMargin: 6
                                    }
                                    Text {
                                        text: "· " + root.downloadActive + " 进行中 / " + root.downloadTotal + " 总数"
                                        color: Theme.textTertiary
                                        font.pixelSize: Theme.fontSm
                                    }
                                    Item { Layout.fillWidth: true }
                                    MacButton {
                                        text: "清空已完成"
                                        variant: "ghost"
                                        size: "sm"
                                        onClicked: DownloadManager.clearCompleted()
                                    }
                                }
                                ListView {
                                    id: queueList
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    model: root.downloadTasks
                                    spacing: 6
                                    delegate: GlassCard {
                                        required property var modelData
                                        width: queueList.width
                                        implicitHeight: 64
                                        cornerRadius: Theme.radius
                                        tintOpacity: 0.45
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            spacing: 10
                                            ProgressRing {
                                                progress: modelData.totalBytes > 0
                                                           ? modelData.receivedBytes / modelData.totalBytes
                                                           : 0
                                                size: 32
                                                strokeWidth: 3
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
                                                    font.pixelSize: 11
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
