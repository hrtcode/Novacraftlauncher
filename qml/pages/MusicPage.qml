import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NovaCraftLauncher

GlassCard {
    id: root
    title: "背景音乐"
    subtitle: "听点 C418 经典，写代码也舒服"

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        // 当前播放
        Rectangle {
            Layout.fillWidth: true
            height: 100
            radius: 12
            color: Qt.rgba(1,1,1,0.04)
            border.color: Qt.rgba(1,1,1,0.08)
            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                Rectangle {
                    width: 50; height: 50; radius: 8
                    color: Theme.accent
                    Text {
                        anchors.centerIn: parent
                        text: MusicPlayer.playing ? "♪" : "♫"
                        color: "white"
                        font.pixelSize: 22
                    }
                }
                Column {
                    spacing: 4
                    Text {
                        text: MusicPlayer.currentTitle || "未播放"
                        color: "white"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Text {
                        text: MusicPlayer.currentArtist || "选择一首背景音乐开始"
                        color: Qt.rgba(1,1,1,0.5)
                        font.pixelSize: 11
                    }
                }
                Item { Layout.fillWidth: true }
                MacButton {
                    text: MusicPlayer.playing ? "⏸" : "▶"
                    onClicked: MusicPlayer.toggle()
                    enabled: MusicPlayer.currentTitle !== ""
                }
            }
        }

        // 进度
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text { text: MusicPlayer.positionText; color: Qt.rgba(1,1,1,0.5); font.pixelSize: 10 }
            MacSlider {
                Layout.fillWidth: true
                from: 0; to: 1
                value: MusicPlayer.progress
                onMoved: MusicPlayer.seek(value)
            }
            Text { text: MusicPlayer.durationText; color: Qt.rgba(1,1,1,0.5); font.pixelSize: 10 }
        }

        // 音量
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text { text: "音量"; color: Qt.rgba(1,1,1,0.6); font.pixelSize: 11 }
            MacSlider {
                Layout.fillWidth: true
                from: 0; to: 100
                value: MusicPlayer.volume
                onMoved: MusicPlayer.volume = value
            }
            Text { text: Math.round(MusicPlayer.volume) + "%"; color: Qt.rgba(1,1,1,0.5); font.pixelSize: 11; Layout.preferredWidth: 36 }
        }

        // 曲目列表
        Text { text: "内置曲目"; color: Qt.rgba(1,1,1,0.6); font.pixelSize: 12; font.weight: Font.DemiBold }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: MusicPlayer.tracks
            clip: true
            spacing: 2
            delegate: Rectangle {
                width: ListView.view.width
                height: 36
                radius: 6
                color: modelData.id === MusicPlayer.currentTrackId
                       ? Qt.rgba(10,132,255,0.2)
                       : ma.containsMouse ? Qt.rgba(1,1,1,0.04) : "transparent"
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10
                    Text {
                        text: (index + 1) + ""
                        color: Qt.rgba(1,1,1,0.4)
                        font.pixelSize: 11
                        font.family: "Consolas"
                        Layout.preferredWidth: 20
                    }
                    Text {
                        Layout.fillWidth: true
                        text: modelData.title
                        color: modelData.id === MusicPlayer.currentTrackId ? Theme.accent : "white"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                    Text {
                        text: modelData.duration
                        color: Qt.rgba(1,1,1,0.4)
                        font.pixelSize: 10
                    }
                }
                MouseArea {
                    id: ma
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: MusicPlayer.playTrack(modelData.id)
                }
            }
        }
    }
}
