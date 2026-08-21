import QtQuick
import NovaCraftLauncher

// Modern aurora glass background drawn on a Canvas. No GPU blur and no
// GraphicalEffects: the softness comes from large Canvas radial gradients
// and translucent overlays. Five blobs drift very slowly over a cool base.
Item {
    id: root

    Canvas {
        id: canvas
        anchors.fill: parent
        renderTarget: Canvas.Image
        renderStrategy: Canvas.Cooperative
        antialiasing: true

        property real t: 0

        Timer {
            interval: 80
            running: true
            repeat: true
            onTriggered: {
                canvas.t += 0.035;
                canvas.requestPaint();
            }
        }

        onPaint: {
            var ctx = getContext("2d");
            var W = width;
            var H = height;
            var minDim = Math.min(W, H);

            // Cool light base.
            ctx.fillStyle = "#eef1f7";
            ctx.fillRect(0, 0, W, H);

            function rgba(r, g, b, a) {
                return "rgba(" + Math.round(r) + "," + Math.round(g) + "," + Math.round(b) + "," + a + ")";
            }

            function drawBlob(cx, cy, r, rgb, alpha) {
                var g = ctx.createRadialGradient(cx, cy, 0, cx, cy, r);
                g.addColorStop(0, rgba(rgb[0], rgb[1], rgb[2], alpha));
                g.addColorStop(0.55, rgba(rgb[0], rgb[1], rgb[2], alpha * 0.25));
                g.addColorStop(1, rgba(rgb[0], rgb[1], rgb[2], 0));
                ctx.fillStyle = g;
                ctx.beginPath();
                ctx.arc(cx, cy, r, 0, Math.PI * 2);
                ctx.fill();
            }

            // --- drifting blobs ------------------------------------------------
            var base = minDim * 0.55;

            // cyan / teal (top-left)
            drawBlob(
                W * (-0.05 + Math.sin(t * 0.30) * 0.07),
                H * (-0.05 + Math.cos(t * 0.22) * 0.07),
                base * 1.05,
                [45, 212, 191],
                0.28
            );

            // indigo (upper-right)
            drawBlob(
                W * (0.78 + Math.cos(t * 0.24) * 0.06),
                H * (-0.08 + Math.sin(t * 0.31) * 0.06),
                base * 1.15,
                [99, 102, 241],
                0.24
            );

            // violet (center-right)
            drawBlob(
                W * (0.68 + Math.sin(t * 0.27) * 0.05),
                H * (0.42 + Math.cos(t * 0.19) * 0.06),
                base * 0.90,
                [139, 92, 246],
                0.22
            );

            // pink (bottom-left)
            drawBlob(
                W * (-0.06 + Math.cos(t * 0.33) * 0.06),
                H * (0.72 + Math.sin(t * 0.25) * 0.06),
                base * 1.05,
                [244, 114, 182],
                0.22
            );

            // blue (bottom-right)
            drawBlob(
                W * (0.55 + Math.sin(t * 0.21) * 0.05),
                H * (0.82 + Math.cos(t * 0.28) * 0.05),
                base * 0.90,
                [96, 165, 250],
                0.18
            );

            // --- top highlight (keeps title/status readable) --------------------
            var topGrad = ctx.createLinearGradient(0, 0, 0, H * 0.45);
            topGrad.addColorStop(0, rgba(255, 255, 255, 0.55));
            topGrad.addColorStop(0.35, rgba(255, 255, 255, 0.18));
            topGrad.addColorStop(1, rgba(255, 255, 255, 0));
            ctx.fillStyle = topGrad;
            ctx.fillRect(0, 0, W, H);

            // --- subtle vignette ------------------------------------------------
            var vig = ctx.createRadialGradient(W * 0.5, H * 0.4, 0, W * 0.5, H * 0.4, Math.max(W, H) * 0.75);
            vig.addColorStop(0, rgba(0, 0, 0, 0));
            vig.addColorStop(1, rgba(0, 0, 0, 0.18));
            ctx.fillStyle = vig;
            ctx.fillRect(0, 0, W, H);
        }
    }
}
