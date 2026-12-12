import QtQuick

// Minimal multi-series line chart. series: [{ values: [..], color: "#..." }]
Canvas {
    id: chart
    property var series: []
    property real referenceValue: NaN
    property color gridColor: Theme.border

    implicitHeight: 140
    onSeriesChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    // A canvas does not paint while hidden, so data that arrived meanwhile is drawn on showing.
    onVisibleChanged: if (visible) requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const pad = 8
        let lo = Infinity, hi = -Infinity, longest = 0
        for (const s of series) {
            for (const v of s.values) {
                lo = Math.min(lo, v)
                hi = Math.max(hi, v)
            }
            longest = Math.max(longest, s.values.length)
        }
        if (!isNaN(referenceValue)) {
            lo = Math.min(lo, referenceValue)
            hi = Math.max(hi, referenceValue)
        }
        if (longest === 0 || !isFinite(lo))
            return
        if (hi === lo) {
            hi += 1
            lo -= 1
        }
        const w = width - pad * 2, h = height - pad * 2
        const x = i => pad + (longest === 1 ? w / 2 : i * w / (longest - 1))
        const y = v => pad + h - (v - lo) / (hi - lo) * h

        ctx.strokeStyle = gridColor
        ctx.lineWidth = 1
        for (let g = 0; g <= 2; ++g) {
            const gy = pad + g * h / 2
            ctx.beginPath()
            ctx.moveTo(pad, gy)
            ctx.lineTo(pad + w, gy)
            ctx.stroke()
        }
        if (!isNaN(referenceValue)) {
            ctx.setLineDash([4, 4])
            ctx.strokeStyle = Theme.textMuted
            ctx.beginPath()
            ctx.moveTo(pad, y(referenceValue))
            ctx.lineTo(pad + w, y(referenceValue))
            ctx.stroke()
            ctx.setLineDash([])
        }
        for (const s of series) {
            // A soft wash under the line, fading to nothing at the bottom.
            if (s.values.length > 1) {
                const c = Qt.lighter(s.color, 1)
                const rgb = Math.round(c.r * 255) + "," + Math.round(c.g * 255) + "," + Math.round(c.b * 255)
                const wash = ctx.createLinearGradient(0, pad, 0, pad + h)
                wash.addColorStop(0, "rgba(" + rgb + "," + (series.length > 1 ? 0.08 : 0.16) + ")")
                wash.addColorStop(1, "rgba(" + rgb + ",0)")
                ctx.fillStyle = wash
                ctx.beginPath()
                ctx.moveTo(x(0), pad + h)
                s.values.forEach((v, i) => ctx.lineTo(x(i), y(v)))
                ctx.lineTo(x(s.values.length - 1), pad + h)
                ctx.closePath()
                ctx.fill()
            }
            ctx.strokeStyle = s.color
            ctx.fillStyle = s.color
            ctx.lineWidth = 2.5
            ctx.lineJoin = "round"
            ctx.beginPath()
            s.values.forEach((v, i) => i === 0 ? ctx.moveTo(x(i), y(v)) : ctx.lineTo(x(i), y(v)))
            ctx.stroke()
            if (s.values.length > 0) {
                const last = s.values.length - 1
                ctx.beginPath()
                ctx.arc(x(last), y(s.values[last]), 3.5, 0, Math.PI * 2)
                ctx.fill()
            }
        }
    }
}
