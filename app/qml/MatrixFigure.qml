import QtQuick

// One Pattern Matrix figure: 1-4 copies of a shape, solid, outlined or striped, in one of four colours.
// Triangles point up, turned `orientation` quarter turns clockwise.
Canvas {
    id: figure
    property int shape: 0       // circle, square, triangle, diamond, hexagon
    property int count: 1       // 1-4
    property int fill: 0        // solid, outline, striped
    property int colourIndex: 0 // into Theme's accent, blue, orange, danger
    property int orientation: 0

    readonly property var palette: [Theme.accent, Theme.blue, Theme.orange, Theme.danger]
    readonly property string paintKey: [shape, count, fill, colourIndex, orientation].join(",")

    onPaintKeyChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onVisibleChanged: if (visible) requestPaint()

    function tracePath(ctx, cx, cy, r) {
        ctx.beginPath()
        if (shape === 0) {
            ctx.arc(cx, cy, r, 0, 2 * Math.PI)
            return
        }
        let points = []
        if (shape === 1) {
            const h = r * 0.82
            points = [[-h, -h], [h, -h], [h, h], [-h, h]]
        } else if (shape === 2) {
            // Up by default; the centroid sits a little low so the triangle looks centred.
            for (let k = 0; k < 3; ++k) {
                const a = -Math.PI / 2 + k * 2 * Math.PI / 3 + orientation * Math.PI / 2
                points.push([r * 1.05 * Math.cos(a), r * 1.05 * Math.sin(a)])
            }
        } else if (shape === 3) {
            points = [[0, -r], [r, 0], [0, r], [-r, 0]]
        } else {
            for (let k = 0; k < 6; ++k) {
                const a = k * Math.PI / 3
                points.push([r * Math.cos(a), r * Math.sin(a)])
            }
        }
        ctx.moveTo(cx + points[0][0], cy + points[0][1])
        for (let i = 1; i < points.length; ++i)
            ctx.lineTo(cx + points[i][0], cy + points[i][1])
        ctx.closePath()
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const side = Math.min(width, height)
        if (side <= 0)
            return
        const ox = (width - side) / 2, oy = (height - side) / 2
        const layouts = [
            [[0.5, 0.5]],
            [[0.27, 0.5], [0.73, 0.5]],
            [[0.5, 0.27], [0.27, 0.73], [0.73, 0.73]],
            [[0.27, 0.27], [0.73, 0.27], [0.27, 0.73], [0.73, 0.73]]
        ]
        const spots = layouts[Math.max(0, Math.min(3, count - 1))]
        const r = side * (count === 1 ? 0.3 : 0.19)
        const colour = palette[Math.max(0, Math.min(3, colourIndex))]
        const line = Math.max(1.5, side / 40)
        ctx.lineWidth = line
        ctx.strokeStyle = colour
        ctx.fillStyle = colour
        for (const s of spots) {
            const cx = ox + s[0] * side, cy = oy + s[1] * side
            tracePath(ctx, cx, cy, r)
            if (fill === 0) {
                ctx.fill()
            } else if (fill === 2) {
                ctx.save()
                ctx.clip()
                ctx.lineWidth = Math.max(1, line * 0.7)
                ctx.beginPath()
                const gap = Math.max(3, side / 22)
                for (let d = -2 * r; d <= 2 * r; d += gap) {
                    ctx.moveTo(cx + d - r, cy + r)
                    ctx.lineTo(cx + d + r, cy - r)
                }
                ctx.stroke()
                ctx.restore()
                tracePath(ctx, cx, cy, r)
                ctx.stroke()
            } else {
                ctx.stroke()
            }
        }
    }
}
