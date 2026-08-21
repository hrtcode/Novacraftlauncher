import QtQuick
import QtQuick.Layouts
import NovaCraftLauncher

// A friendly first-run onboarding that fades out when a version exists.
Item {
    id: root
    anchors.fill: parent
    signal dismissed()

    property bool hasVersions: VersionManager.installed.length > 0

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
        z: 100
        opacity: root.hasVersions ? 0 : 1
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.durSlow; easing.type: Easing.OutCubic } }

        ColumnLayout {
            anchors.centerIn: parent
            spacing: Theme.spacingLg
            width: Math.min(parent.width - 80, 520)

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                width: 64; height: 64; radius: 18
                color: "transparent"
                border.width: 2
                border.color: "#1d1d1f"
Text {
                    anchors.centerIn: parent
                    text: "N"
                    color: "#1d1d1f"
                    font.pixelSize: 32
                    font.weight: Font.Black
                }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "欢迎来到 Nova Craft 启动器"
                color: Theme.textPrimary
                font.pixelSize: Theme.fontDisplay
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                text: "A modern, native launcher for Minecraft. Sign in, pick a version, and you're in. We'll grab the assets in parallel and the UI is built for speed."
                color: Theme.textSecondary
                font.pixelSize: Theme.fontLg
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }
            Item { height: 8 }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: Theme.spacing
                MacButton {
                    text: "Get started"
                    variant: "filled"
                    size: "lg"
                    onClicked: root.dismissed()
                }
                MacButton {
                    text: "Browse versions"
                    variant: "ghost"
                    size: "lg"
                    onClicked: root.dismissed()
                }
            }
        }

        MouseArea { anchors.fill: parent; preventStealing: true } // keeps focus
    }
}
