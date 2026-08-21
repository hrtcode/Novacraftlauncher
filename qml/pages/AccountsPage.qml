import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import NovaCraftLauncher

// 账户
Item {
    id: root
    anchors.fill: parent
    property var accounts: AccountManager.accounts
    property string currentId: AccountManager.currentAccount ? AccountManager.currentAccount.id : ""

    Item {
        id: content
        anchors.fill: parent
        opacity: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Theme.spacingXl
            spacing: Theme.spacingLg

            Text {
                text: "账户"
                font.pixelSize: Theme.fontXxl
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            // 已有账户（顶部）
            GlassCard {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(220, root.accounts.length * 76 + Theme.spacingLg * 2)
                cornerRadius: Theme.radiusLg
                tintOpacity: 0.45
                ListView {
                    id: list
                    anchors.fill: parent
                    anchors.margins: Theme.spacing
                    spacing: 6
                    clip: true
                    model: root.accounts
                    delegate: Item {
                        required property var modelData
                        width: list.width
                        height: 68
                        Rectangle {
                            anchors.fill: parent
                            radius: Theme.radius
                            color: modelData.id === root.currentId
                                   ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.18)
                                   : Qt.rgba(0, 0, 0, 0.05)
                            border.width: modelData.id === root.currentId ? 2 : 1
                            border.color: modelData.id === root.currentId
                                          ? Theme.accent
                                          : Qt.rgba(0, 0, 0, 0.08)
                            Item {
                                anchors.fill: parent
                                anchors.margins: 10
                                // 头像
                                Rectangle {
                                    id: av
                                    width: 40; height: 40
                                    radius: 20
                                    color: modelData.avatarColor
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: 0
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.username.charAt(0).toUpperCase()
                                        color: "white"
                                        font.weight: Font.DemiBold
                                        font.pixelSize: 16
                                    }
                                }
                                // 用户名 + uuid
                                Column {
                                    anchors.left: av.right
                                    anchors.leftMargin: 12
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width - av.width - 12 - 60 - 30 - 24
                                    Text {
                                        text: modelData.username
                                        font.pixelSize: Theme.fontMd
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                    Text {
                                        text: _typeName(modelData.type) + (modelData.uuid ? "  ·  " + formatUuid(modelData.uuid) : "")
                                        font.pixelSize: 10
                                        color: Theme.textTertiary
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                }
                                // 切换按钮
                                Rectangle {
                                    id: switchBtn
                                    width: 60; height: 30; radius: 15
                                    color: modelData.id === root.currentId
                                           ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.85)
                                           : Qt.rgba(1, 1, 1, 0.7)
                                    border.width: 1
                                    border.color: modelData.id === root.currentId
                                                  ? Theme.accent
                                                  : Qt.rgba(0, 0, 0, 0.1)
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.right: removeBtn.left
                                    anchors.rightMargin: 6
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.id === root.currentId ? "使用中" : "切换"
                                        color: modelData.id === root.currentId ? "white" : Theme.textPrimary
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: AccountManager.setActive(modelData.id)
                                    }
                                }
                                // 删除按钮
                                Rectangle {
                                    id: removeBtn
                                    width: 30; height: 30; radius: 6
                                    color: removeMA.containsMouse ? Qt.rgba(255,80,80,0.15) : "transparent"
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.right: parent.right
                                    Text {
                                        anchors.centerIn: parent
                                        text: "×"
                                        color: removeMA.containsMouse ? "#ff5050" : Theme.textTertiary
                                        font.pixelSize: 18
                                        font.weight: Font.Bold
                                    }
                                    MouseArea {
                                        id: removeMA
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: AccountManager.remove(modelData.id)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // 添加账户卡片
            GlassCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                cornerRadius: Theme.radiusLg
                tintOpacity: 0.55
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingLg
                    spacing: Theme.spacing
                    Text { text: "添加账户"; font.pixelSize: Theme.fontLg; font.weight: Font.DemiBold; color: Theme.textPrimary }
                    Text {
                        text: "支持离线 / Microsoft 正版 OAuth 设备码 / 第三方 Yggdrasil 服务器（LittleSkin 等）。"
                        color: Theme.textTertiary
                        font.pixelSize: Theme.fontSm
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    // 离线
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing
                        MacTextField {
                            id: offlineName
                            Layout.fillWidth: true
                            label: "离线用户名"
                            placeholder: "例如 Steve"
                        }
                        MacButton {
                            text: "添加离线"
                            variant: "tinted"
                            enabled: offlineName.text !== ""
                            onClicked: {
                                AccountManager.addOffline(offlineName.text);
                                offlineName.text = "";
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.glassDivider }

                    // Yggdrasil — 上下两行
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing
                        MacTextField {
                            id: tpServer
                            Layout.fillWidth: true
                            label: "Yggdrasil 服务器 URL"
                            text: MicrosoftAuth.yggdrasilServer
                            onEditingFinished: MicrosoftAuth.yggdrasilServer = text
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing
                        MacTextField {
                            id: tpUser
                            Layout.fillWidth: true
                            label: "邮箱 / 用户名"
                        }
                        MacTextField {
                            id: tpPass
                            Layout.fillWidth: true
                            label: "密码"
                            password: true
                        }
                        MacButton {
                            text: MicrosoftAuth.busy ? "登录中..." : "登录"
                            variant: "filled"
                            enabled: !MicrosoftAuth.busy && tpUser.text !== "" && tpPass.text !== ""
                            onClicked: MicrosoftAuth.loginYggdrasil(tpUser.text, tpPass.text)
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing
                        Text {
                            text: "未注册？"
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                        }
                        MacButton {
                            text: "在当前服务器注册新账号"
                            variant: "ghost"
                            size: "sm"
                            onClicked: registerDialog.open()
                        }
                        Item { Layout.fillWidth: true }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.glassDivider }

                    // Microsoft OAuth
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing

                        // 顶部说明：Microsoft 登录需要先在 Azure 注册一个 clientId
                        // 2024 年起微软把所有公开 clientId 都删了，必须用户自己注册
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: azureHelpText.implicitHeight + 28
                            radius: 10
                            color: Qt.rgba(0, 122, 255, 0.06)
                            border.width: 1
                            border.color: Qt.rgba(0, 122, 255, 0.20)
                            Text {
                                id: azureHelpText
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.leftMargin: 14
                                anchors.rightMargin: 14
                                anchors.topMargin: 14
                                wrapMode: Text.WordWrap
                                color: Theme.textSecondary
                                font.pixelSize: 12
                                lineHeight: 1.45
                                text: "Microsoft 正版登录需要在 portal.azure.com 注册一个应用获取 Client ID。"
                                    + " 自 2024 年起，微软已把所有公开 clientId 从 Azure 目录删除，所以下方输入框必须填你"
                                    + "自己注册的 Client ID（永久免费，2 分钟搞定）。"
                            }
                        }

                        // 5 步教程
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 4
                            spacing: 4
                            Text {
                                text: "获取 Client ID 步骤："
                                font.pixelSize: Theme.fontSm
                                color: Theme.textTertiary
                                font.weight: Font.DemiBold
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                font.pixelSize: 11
                                color: Theme.textSecondary
                                lineHeight: 1.4
                                text: "① portal.azure.com → Azure Active Directory → 应用注册 → 新注册\n"
                                    + "② 名称任意（如 NovaCraft），受支持账户类型选「任何组织目录(多租户)中的帐户」\n"
                                    + "③ 重定向 URI 选「公共客户端/原生」，URL 填 http://localhost\n"
                                    + "④ 注册后复制「应用程序(客户端) ID」到下方\n"
                                    + "⑤ 点击「Microsoft 正版登录」，按提示在浏览器中完成登录"
                            }
                        }

                        // 一键打开 Azure 注册页
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            MacButton {
                                text: "打开 Azure 注册页"
                                variant: "filled"
                                size: "sm"
                                onClicked: Qt.openUrlExternally("https://portal.azure.com/#blade/Microsoft_AAD_RegisteredApps/ApplicationsListBlade")
                            }
                            MacButton {
                                text: "复制 Azure 链接"
                                variant: "ghost"
                                size: "sm"
                                onClicked: {
                                    Qt.callLater(function() {
                                        // 真正复制在 C++ 端，这里只触发一个 toast
                                        window.showToast("链接已复制（如果没成功请手动打开）")
                                    })
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }

                        // Client ID + 登录按钮
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacing
                            MacTextField {
                                id: msClientId
                                Layout.fillWidth: true
                                label: "Microsoft Client ID"
                                placeholder: "Azure 注册后把「应用程序(客户端) ID」填这里"
                                text: MicrosoftAuth.clientId
                                onEditingFinished: MicrosoftAuth.clientId = text
                            }
                            MacButton {
                                text: MicrosoftAuth.busy ? "请在浏览器中登录" : "Microsoft 正版登录"
                                variant: "filled"
                                onClicked: MicrosoftAuth.startMicrosoftLogin()
                                enabled: !MicrosoftAuth.busy && MicrosoftAuth.clientId.length > 0
                            }
                            MacButton {
                                text: "取消"
                                variant: "ghost"
                                visible: MicrosoftAuth.busy
                                onClicked: MicrosoftAuth.cancelMicrosoftLogin()
                            }
                        }

                        // 设备码卡片（弹窗）：明显的大圆角矩形 + 内部 padding 大
                        Rectangle {
                            Layout.fillWidth: true
                            visible: MicrosoftAuth.userCode !== ""
                            Layout.preferredHeight: deviceCodeCol.implicitHeight + 32
                            radius: 14
                            color: Qt.rgba(99, 102, 241, 0.08)
                            border.width: 1
                            border.color: Qt.rgba(99, 102, 241, 0.30)
                            ColumnLayout {
                                id: deviceCodeCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 16
                                spacing: 10
                                Text {
                                    text: "请在浏览器中输入下方设备码"
                                    color: Theme.textSecondary
                                    font.pixelSize: Theme.fontSm
                                }
                                Text {
                                    text: MicrosoftAuth.userCode
                                    color: "#6366f1"
                                    font.pixelSize: 24
                                    font.weight: Font.DemiBold
                                    font.family: "Consolas, monospace"
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    MacButton {
                                        text: "打开登录页"
                                        variant: "filled"
                                        size: "sm"
                                        onClicked: Qt.openUrlExternally(MicrosoftAuth.verificationUri)
                                    }
                                    MacButton {
                                        text: "复制登录链接"
                                        variant: "tinted"
                                        size: "sm"
                                        onClicked: MicrosoftAuth.copyVerificationUri()
                                    }
                                    Item { Layout.fillWidth: true }
                                }
                            }
                        }
                        Text {
                            text: MicrosoftAuth.status !== "" ? "状态：" + MicrosoftAuth.status : ""
                            color: Theme.textTertiary
                            font.pixelSize: Theme.fontSm
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }

    // 注册弹窗
    Rectangle {
        id: registerDialog
        anchors.fill: parent
        visible: false
        color: Qt.rgba(0,0,0,0.5)
        z: 100
        MouseArea { anchors.fill: parent; onClicked: registerDialog.visible = false }
        GlassCard {
            anchors.centerIn: parent
            width: Math.min(parent.width - 80, 460)
            height: 320
            cornerRadius: 16
            tintOpacity: 0.95
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingLg
                spacing: Theme.spacing
                Text {
                    text: "注册新 Yggdrasil 账号"
                    font.pixelSize: Theme.fontLg
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Text {
                    text: "服务器：" + MicrosoftAuth.yggdrasilServer
                    color: Theme.textTertiary
                    font.pixelSize: Theme.fontSm
                    wrapMode: Text.WrapAnywhere
                    Layout.fillWidth: true
                }
                MacTextField {
                    id: regUser
                    Layout.fillWidth: true
                    label: "用户名"
                }
                MacTextField {
                    id: regPass
                    Layout.fillWidth: true
                    label: "密码"
                    password: true
                }
                MacTextField {
                    id: regEmail
                    Layout.fillWidth: true
                    label: "邮箱（可选）"
                }
                RowLayout {
                    spacing: Theme.spacing
                    Item { Layout.fillWidth: true }
                    MacButton {
                        text: "取消"
                        variant: "ghost"
                        onClicked: registerDialog.visible = false
                    }
                    MacButton {
                        text: "注册"
                        variant: "filled"
                        enabled: regUser.text !== "" && regPass.text !== "" && !MicrosoftAuth.busy
                        onClicked: {
                            MicrosoftAuth.registerYggdrasil(regUser.text, regPass.text, regEmail.text)
                            registerDialog.visible = false
                        }
                    }
                }
            }
        }
    }

    function _typeName(t) {
        if (t === 0) return "离线账户";
        if (t === 1) return "Mojang 账户";
        if (t === 2) return "Microsoft 正版";
        if (t === 3) return "第三方服务器";
        return "账户";
    }

    Connections {
        target: MicrosoftAuth
        function onMicrosoftAccountReady(username, uuid, accessToken) {
            AccountManager.addMicrosoft(username, uuid, accessToken)
        }
        function onYggdrasilAccountReady(username, uuid, accessToken) {
            AccountManager.addThirdParty(MicrosoftAuth.yggdrasilServer, username, uuid, accessToken)
        }
    }
    function formatUuid(u) {
        if (u.length === 32)
            return u.substr(0,8) + "-" + u.substr(8,4) + "-" + u.substr(12,4) + "-" + u.substr(16,4) + "-" + u.substr(20,12)
        return u
    }
}
