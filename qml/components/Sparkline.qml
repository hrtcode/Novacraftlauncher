import QtQuick
import NovaCraftLauncher

// A minimalist sparkline for download speed visualization.
Item {
    id: root
    property var samples: []   // array of numbers
    property color stroke: Theme.accent
    property color fill: Qt.rgba(10/255, 132/255, 1, 0.20)
    property real lineWidth: 1.6

    implicitWidth: 120
    implicitHeight: 36

    readonly property real _max: {
        let m = 0.0001;
        for (const v of samples) if (v > m) m = v;
        return m;
    }

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            if (root.samples.length < 2) return;
            const w = width, h = height;
            const n = root.samples.length;
            const step = w / (n - 1);
            ctx.beginPath();
            for (let i = 0; i < n; ++i) {
                const x = i * step;
                const y = h - (root.samples[i] / root._max) * h;
                if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
            }
            ctx.lineTo(w, h);
            ctx.lineTo(0, h);
            ctx.closePath();
            ctx.fillStyle = root.fill;
            ctx.fill();

            ctx.beginPath();
            for (let i = 0; i < n; ++i) {
                const x = i * step;
                const y = h - (root.samples[i] / root._max) * h;
                if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
            }
            ctx.lineWidth = root.lineWidth;
            ctx.strokeStyle = root.stroke;
            ctx.lineJoin = "round";
            ctx.stroke();
        }
    }

    onSamplesChanged: canvas.requestPaint()
}
