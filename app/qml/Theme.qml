pragma Singleton
import QtQuick
import QuantPrep

QtObject {
    // Tonal layers, darkest first. The top of each page (and the app bar) is lifted a little toward
    // backgroundTop, fading into the background; cards fade from surfaceTop into surface.
    readonly property color background: "#0D121B"
    readonly property color backgroundTop: "#141D2C"
    readonly property color surface: "#151C28"
    readonly property color surfaceTop: "#1A2333"
    readonly property color surfaceHigh: "#1E2736"
    readonly property color border: "#263044"
    // A faint light edge along the top of raised things (icons, cards); mostly transparent.
    readonly property color sheen: "#14FFFFFF"
    readonly property color text: "#E8EDF5"
    readonly property color textMuted: "#8A97AC"
    readonly property color accent: "#3DDC97"
    readonly property color accentText: "#04130C"
    readonly property color blue: "#5AA9FF"
    readonly property color orange: "#FFB454"
    readonly property color danger: "#FF6B6B"
    readonly property color warning: "#FFC861"

    // Highlighter colours: bright marker backgrounds with dark text, readable on the dark theme.
    readonly property var highlightColors: ["#F7D354", "#7EE2A8", "#8EC5FF", "#FF9FCB"]
    readonly property var highlightNames: ["Yellow", "Green", "Blue", "Pink"]
    readonly property color highlightInk: "#10141C"
    readonly property color selection: "#3B6EA8"

    // Paper-white for cards and dice drawn on the dark theme.
    readonly property color paper: "#F4F1EA"

    // Corner radii: cards, small controls (fields, tiles), large cards and bottom sheets.
    readonly property int radius: 16
    readonly property int radiusSmall: 12
    readonly property int radiusLarge: 20
    readonly property int radiusSheet: 28
    // The minimum height of anything you tap.
    readonly property int tapTarget: 48

    // Type scale (pixel sizes).
    readonly property int fontDisplay: 56
    readonly property int fontAppBar: 20
    readonly property int fontHeadline: 22
    readonly property int fontTitle: 17
    readonly property int fontBody: 14
    readonly property int fontBodySmall: 13
    readonly property int fontLabel: 12
    readonly property int fontCaption: 11
    // Headings sit a little tighter than body text; the big score tighter still.
    readonly property real headingSpacing: -0.3
    readonly property real displaySpacing: -1.5
    // Small all-caps section labels.
    readonly property real labelSpacing: 1.2

    // How far the page-top glow reaches.
    readonly property int glowHeight: 280

    // Motion: short and decelerating (OutCubic). Settings › Reduce motion makes them all instant.
    readonly property bool reduceMotion: AppSettings.reduceMotion
    readonly property bool animate: !reduceMotion
    readonly property int motionFast: reduceMotion ? 0 : 120
    readonly property int motionMedium: reduceMotion ? 0 : 180
    readonly property int motionCountUp: reduceMotion ? 0 : 200

    readonly property int gutter: 16
    // Content stops growing past this width on tablets, foldables and desktop windows.
    readonly property int maxContentWidth: 640

    function tint(c, alpha) {
        return Qt.rgba(c.r, c.g, c.b, alpha)
    }

    function clock(seconds) {
        const s = Math.max(0, Math.ceil(seconds))
        const m = Math.floor(s / 60)
        const r = s % 60
        return m + ":" + (r < 10 ? "0" : "") + r
    }
}
