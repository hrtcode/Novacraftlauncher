import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import NovaCraftLauncher

ApplicationWindow {
    id: window
    width: 960
    height: 640
    minimumWidth: 800
    minimumHeight: 560
    visible: true
    title: "Nova Craft 启动器"
    color: "transparent"
    // 隐藏 Windows 自带标题栏 / 边框，自己用 QML 画
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint
    // 双击标题栏最大化；和 TitleBar drag 配套
    property bool maximized: false

    property string currentPage: "home"
    Component.onCompleted: if (typeof InitialPage !== "undefined" && InitialPage) currentPage = InitialPage
    property var    toastQueue: []

    function showToast(msg) {
        toastQueue.push({ text: msg, age: 0 });
        toastQueueChanged();
    }

    Timer {
        interval: 50
        running: window.toastQueue.length > 0
        repeat: true
        onTriggered: {
            const next = window.toastQueue.slice();
            for (let i = 0; i < next.length; ++i) next[i].age += 50;
            while (next.length && next[0].age > 4000) next.shift();
            window.toastQueue = next;
        }
    }

    Shortcut { sequence: "Ctrl+1"; onActivated: window.currentPage = "home" }
    Shortcut { sequence: "Ctrl+3"; onActivated: window.currentPage = "resources" }
    Shortcut { sequence: "Ctrl+4"; onActivated: window.currentPage = "lobby" }
    Shortcut { sequence: "Ctrl+5"; onActivated: window.currentPage = "worlds" }
    Shortcut { sequence: "Ctrl+6"; onActivated: window.currentPage = "servers" }
    Shortcut { sequence: "Ctrl+7"; onActivated: window.currentPage = "modpacks" }
    Shortcut { sequence: "Ctrl+8"; onActivated: window.currentPage = "accounts" }
    Shortcut { sequence: "Ctrl+9"; onActivated: window.currentPage = "settings" }
    Shortcut { sequence: "F1";     onActivated: window.currentPage = "help" }

    // 窗口圆角 + 阴影 + 边缘高光（frameless 后，hit test 区域由这个 Rectangle 决定）
    Rectangle {
        id: windowFrame
        anchors.fill: parent
        color: "transparent"
        radius: 14
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, 0.18)
    }

    Item {
        id: shell
        anchors.fill: parent
        anchors.margins: 0
        clip: true

        // 动态极光背景
        AppBackground {
            id: bg
            anchors.fill: parent
        }

        Row {
            anchors.fill: parent
            spacing: 0

            Sidebar {
                id: sidebar
                width: Theme.sidebarWidth
                height: parent.height
                currentPage: window.currentPage
                playerName: AccountManager.currentUsername || "玩家"
                playerColor: AccountManager.currentAccount ? AccountManager.currentAccount.avatarColor : "#0a84ff"
                avatarLetter: (AccountManager.currentUsername || "P").charAt(0).toUpperCase()
                onPageSelected: function(name) { window.currentPage = name; }
            }

            Column {
                width: parent.width - sidebar.width
                height: parent.height
                spacing: 0

                TitleBar {
                    id: titlebar
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: Theme.titlebarHeight
                    title: titleFor(window.currentPage)
                    onMinimizeRequested: window.showMinimized()
                    onMaximizeToggleRequested: {
                        if (window.maximized) {
                            window.showNormal();
                            window.maximized = false;
                        } else {
                            window.showMaximized();
                            window.maximized = true;
                        }
                    }
                    onCloseRequested: Qt.quit()
                }

                // 状态条
                Rectangle {
                    width: parent.width
                    height: Theme.statusbarHeight
                    color: "transparent"

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 1
                        color: Theme.glassDivider
                    }
                    Row {
                        anchors.left: parent.left
                        anchors.leftMargin: 20
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 10
                        ProgressRing {
                            visible: LauncherManager.progress > 0 && LauncherManager.progress < 100
                            progress: LauncherManager.progress / 100
                            size: 14
                            strokeWidth: 2
                        }
                        Text {
                            text: LauncherManager.statusMessage
                            color: Theme.textSecondary
                            font.pixelSize: 11
                        }
                    }
                    Row {
                        anchors.right: parent.right
                        anchors.rightMargin: 20
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 10
                        Text {
                            text: DownloadManager.totalCount + " 下载 · "
                                  + DownloadManager.activeCount + " 进行中"
                            color: Theme.textTertiary
                            font.pixelSize: 11
                        }
                        StatusBadge {
                            kind: EasyTierManager.running ? "success" : "offline"
                            text: EasyTierManager.running ? "联机中" : "未联机"
                        }
                        StatusBadge {
                            kind: AccountManager.currentAccount
                                  ? (AccountManager.currentAccount.type === 0 ? "offline" : "success")
                                  : "offline"
                            text: AccountManager.currentAccount
                                  ? (AccountManager.currentAccount.type === 0 ? "离线" : "正版")
                                  : "无账户"
                        }
                    }
                }

                Item {
                    id: pageHost
                    width: parent.width
                    height: parent.height - titlebar.height - Theme.statusbarHeight
                    clip: true

                    Loader {
                        id: pageLoader
                        objectName: "pageLoader"
                        anchors.fill: parent
                        // inline switch（不用函数，确保 binding 跟踪 currentPage）
                        sourceComponent: {
                            switch (window.currentPage) {
                                case "resources": return resourcesComp;
                                case "mods":      return modsComp;
                                case "lobby":     return lobbyComp;
                                case "worlds":    return worldsComp;
                                case "servers":   return serversComp;
                                case "modpacks":  return modpacksComp;
                                case "localserver": return localServerComp;
                                case "music":     return musicComp;
                                case "crash":     return crashComp;
                                case "accounts":  return accountsComp;
                                case "settings":  return settingsComp;
                                case "help":      return helpComp;
                                default:          return homeComp;
                            }
                        }
                        asynchronous: false
                        onLoaded: {
                            // 兜底 anchor
                            item.anchors.fill = pageLoader
                        }
                    }

                    function _pageComponent() {
                        switch (window.currentPage) {
                            case "resources": return resourcesComp;
                            case "mods":      return modsComp;
                            case "lobby":     return lobbyComp;
                            case "worlds":    return worldsComp;
                            case "servers":   return serversComp;
                            case "modpacks":  return modpacksComp;
                            case "localserver": return localServerComp;
                            case "music":     return musicComp;
                            case "crash":     return crashComp;
                            case "accounts":  return accountsComp;
                            case "settings":  return settingsComp;
                            case "help":      return helpComp;
                            default:          return homeComp;
                        }
                    }
                }
            }
        }
    }

    function titleFor(p) {
        switch (p) {
            case "resources": return "资源中心";
            case "mods":      return "模组";
            case "lobby":     return "联机大厅";
            case "worlds":    return "我的世界";
            case "servers":   return "服务器";
            case "modpacks":  return "整合包";
            case "localserver": return "本地服务端";
            case "music":     return "背景音乐";
            case "crash":     return "崩溃分析";
            case "accounts":  return "账户";
            case "settings":  return "设置";
            case "help":      return "帮助";
            default:          return "主页";
        }
    }

    Component { id: homeComp;      HomePage     { onNavigateTo: function(p) { window.currentPage = p; } onInstallRequested: function(id) { VersionManager.installVersion(id); window.showToast("已加入安装: " + id); } } }
    Component { id: resourcesComp; ResourcesPage { } }
    Component { id: modsComp;      ModsPage     { } }
    Component { id: lobbyComp;     LobbyPage    { } }
    Component { id: worldsComp;    WorldsPage   { } }
    Component { id: serversComp;   ServersPage  { } }
    Component { id: modpacksComp;  ModpacksPage { } }
    Component { id: localServerComp; LocalServerPage { } }
    Component { id: musicComp;     MusicPage    { } }
    Component { id: crashComp;     CrashAnalysisPage { } }
    Component { id: accountsComp;  AccountsPage { } }
    Component { id: settingsComp;  SettingsPage { } }
    Component { id: helpComp;      HelpPage     { } }

    // 浮在所有内容之上的 toast（sidebar 右侧上方，避开 TitleBar 居中标题）
    // 自绘大圆角矩形 + 状态圆点 + 留白 padding，不再用 GlassCard（避免 16px 硬 padding 让弹窗紧贴文字）
    Item {
        id: toastHost
        anchors.left: sidebar.right
        anchors.top: parent.top
        anchors.leftMargin: 16
        anchors.topMargin: 60
        width: parent.width - sidebar.width
        height: childrenRect.height + 24

        Column {
            anchors.left: parent.left
            spacing: 10
            Repeater {
                model: window.toastQueue
                delegate: Rectangle {
                    required property var modelData
                    readonly property bool isError: modelData.text.startsWith("⚠") || modelData.level === "error"
                    readonly property color dotColor: isError ? Theme.danger
                                                       : modelData.level === "success" ? Theme.success
                                                       : Theme.accent
                    width: Math.min(window.width - sidebar.width - 80, 480)
                    height: 52
                    radius: 14
                    color: Qt.rgba(1, 1, 1, 0.95)
                    border.width: 1
                    border.color: Qt.rgba(0, 0, 0, 0.08)
                    // 软阴影（用第二个 Rectangle 模拟）
                    Rectangle {
                        anchors.fill: parent
                        anchors.topMargin: 2
                        anchors.bottomMargin: -3
                        anchors.leftMargin: 0
                        anchors.rightMargin: 0
                        radius: parent.radius
                        color: Qt.rgba(0, 0, 0, 0.10)
                        opacity: 0.4
                        z: -1
                    }
                    opacity: modelData.age < 200 ? modelData.age / 200
                              : (modelData.age > 3500 ? (4000 - modelData.age) / 500 : 1)
                    Behavior on opacity { NumberAnimation { duration: 100 } }

                    // 状态圆点（左侧）
                    Rectangle {
                        width: 10; height: 10
                        radius: 5
                        color: parent.dotColor
                        anchors.left: parent.left
                        anchors.leftMargin: 16
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    // 文字（左侧 36 留白，右侧 16）
                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: 38
                        anchors.right: parent.right
                        anchors.rightMargin: 16
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.modelData.text
                        color: Theme.textPrimary
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }

    Connections {
        target: LauncherManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
        function onLogLine(line)  { /* logs go to HomePage 启动日志, not toast */ }
    }
    Connections {
        target: AccountManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)   { window.showToast("⚠ " + message); }
    }
    Connections {
        target: ModManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)   { window.showToast("⚠ " + message); }
    }
    Connections {
        target: JavaUtils
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: VersionManager
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: EasyTierManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: ServerManager
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: WorldManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: ResourcePackManager
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: ModpackManager
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: MojangApi
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: AssetDownloader
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: JavaDownloader
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: ModpackInstaller
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: CrashAnalyzer
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: ServerController
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: InstanceManager
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: MusicPlayer
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
    Connections {
        target: BackgroundManager
        function onNotify(message) { window.showToast(message); }
    }
    Connections {
        target: MicrosoftAuth
        function onNotify(message) { window.showToast(message); }
        function onError(message)  { window.showToast("⚠ " + message); }
    }
}
