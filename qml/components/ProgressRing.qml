import QtQuick
import NovaCraftLauncher

// Animated circular progress ring.
Item {
    id: root
    property real progress: 0       // 0..1
    property real size: 24
    property real strokeWidth: 3
    property color ringColor: Theme.accent
    property color trackColor: Theme.surfaceSunken

    implicitWidth: size
    implicitHeight: size

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true
        rotation: -90
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            const r = Math.min(width, height) / 2 - root.strokeWidth / 2;
            const cx = width / 2, cy = height / 2;
            ctx.beginPath();
            ctx.arc(cx, cy, r, 0, Math.PI * 2);
            ctx.lineWidth = root.strokeWidth;
            ctx.strokeStyle = root.trackColor;
            ctx.stroke();

            if (root.progress > 0) {
                ctx.beginPath();
                ctx.arc(cx, cy, r, 0, Math.PI * 2 * Math.min(1, root.progress));
                ctx.lineCap = "round";
                ctx.lineWidth = root.strokeWidth;
                ctx.strokeStyle = root.ringColor;
                ctx.stroke();
            }
        }
    }

    Behavior on progress {
        NumberAnimation { duration: Theme.dur; easing.type: Easing.OutCubic }
    }

    onProgressChanged: canvas.requestPaint()
    onStrokeWidthChanged: canvas.requestPaint()
    onRingColorChanged: canvas.requestPaint()
    onTrackColorChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()
}
