import QtQuick
import QtQuick.Controls
import NovaCraftLauncher

// A floating-label macOS text field.
Rectangle {
    id: root
    property alias  text: input.text
    property alias  placeholder: input.placeholderText
    property string label: ""
    property string iconSource: ""
    property bool   password: false
    property int    fieldHeight: 36
    property alias  inputItem: input
    signal accepted()
    signal editingFinished()

    implicitHeight: fieldHeight
    radius: Theme.radius
    color: input.activeFocus ? Theme.surfaceRaised : Theme.surfaceAlt
    border.width: input.activeFocus ? 2 : 1
    border.color: input.activeFocus ? Theme.accent : Theme.border

    Behavior on color {
        ColorAnimation { duration: Theme.durFast }
    }
    Behavior on border.color {
        ColorAnimation { duration: Theme.durFast }
    }

    Image {
        id: icon
        visible: root.iconSource !== ""
        source: root.iconSource
        sourceSize: Qt.size(16, 16)
        smooth: true
        width: 16; height: 16
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        opacity: 0.55
    }

    TextField {
        id: input
        anchors.fill: parent
        anchors.leftMargin: icon.visible ? 32 : 12
        anchors.rightMargin: 12
        verticalAlignment: TextInput.AlignVCenter
        font.pixelSize: Theme.fontMd
        color: Theme.textPrimary
        echoMode: root.password ? TextInput.Password : TextInput.Normal
        background: null
        selectionColor: Theme.accent
        selectedTextColor: "white"
        placeholderTextColor: Theme.textTertiary
        // 不再把 label 当 placeholder，避免和浮动 label 重叠
        // —— 调用方需要提示文字时直接写 placeholder: "..."
        onAccepted: root.accepted()
        onEditingFinished: root.editingFinished()
    }

    // Floating label —— 只在空 + 无焦点时显示（避开 placeholder）
    Text {
        visible: root.label !== "" && input.text === "" && !input.activeFocus
        text: root.label
        font.pixelSize: Theme.fontMd
        color: Theme.textTertiary
        anchors.left: parent.left
        anchors.leftMargin: icon.visible ? 32 : 12
        anchors.verticalCenter: parent.verticalCenter
    }
}
