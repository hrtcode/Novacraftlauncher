import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NovaCraftLauncher

GlassCard {
    id: root
    title: "崩溃分析"
    subtitle: "智能诊断游戏崩溃，给出修复建议"

    ColumnLayout {
        anchors.fill: parent
        spacing: 14

        // 顶部：选择日志
        RowLayout {
            spacing: 12
            MacButton {
                text: "📂 选择日志"
                onClicked: {
                    var files = CrashAnalyzer.listCrashFiles()
                    if (files.length === 0) {
                        window.showToast("没有找到崩溃日志")
                    } else {
                        window.showToast("找到 " + files.length + " 个崩溃日志")
                    }
                }
            }
            MacButton {
                text: "📋 从剪贴板读取"
                onClicked: {
                    var text = CrashAnalyzer.fromClipboard()
                    if (text) {
                        window.showToast("已读取 " + text.length + " 字符")
                    }
                }
            }
            MacButton {
                text: "🔄 刷新"
                onClicked: CrashAnalyzer.refresh()
            }
        }

        // 分析结果
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 10
            color: Qt.rgba(1,1,1,0.03)
            border.color: Qt.rgba(1,1,1,0.08)
            ListView {
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                model: CrashAnalyzer.findings
                spacing: 6
                delegate: Rectangle {
                    width: ListView.view.width
                    height: 64
                    radius: 8
                    color: Qt.rgba(0,0,0,0.2)
                    border.width: 1
                    border.color: modelData.severity === "high"
                                  ? Qt.rgba(255,69,58,0.5)
                                  : modelData.severity === "medium"
                                  ? Qt.rgba(255,159,10,0.5)
                                  : Qt.rgba(48,209,88,0.4)
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 2
                        Text {
                            text: modelData.title
                            color: "white"
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: modelData.detail
                            color: Qt.rgba(1,1,1,0.6)
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }

        // 状态
        Text {
            text: CrashAnalyzer.status
            color: Qt.rgba(1,1,1,0.5)
            font.pixelSize: 11
        }
    }
}
