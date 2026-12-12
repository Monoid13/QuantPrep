import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The score at the top of a results screen. When it comes into view a numeric score counts up to its value,
// and a new-best badge pops in (both instant with Settings › Reduce motion).
Rectangle {
    id: header
    property string label: "Score"
    property string value: ""
    property string caption: ""
    property bool highlight: false
    // A pill above the score, e.g. a new personal best.
    property string badge: highlight ? "★ New personal best" : ""
    property color valueColor: Theme.accent

    // The count-up: 0..1 through the animation, 1 when settled.
    property real countProgress: 1
    // The value split into text before the number, its sign, digits and decimals, and text after:
    // "+12.5", "$1,234", "−3% Kelly". Anything without a number (or with two, like "5 / 20") is shown as it is.
    readonly property var valueParts: {
        const m = /^([^\d−+-]*)([−+-]?)(\d{1,3}(?:,\d{3})+|\d+)(\.\d+)?([^\d]*)$/.exec(value)
        if (!m)
            return null
        return { before: m[1], sign: m[2], number: Number((m[3] + (m[4] || "")).replace(/,/g, "")),
                 decimals: m[4] ? m[4].length - 1 : 0, grouped: m[3].indexOf(",") >= 0, after: m[5] }
    }
    readonly property string shownValue: {
        if (!valueParts || countProgress >= 1)
            return value
        const n = (valueParts.number * countProgress).toFixed(valueParts.decimals)
        const digits = valueParts.grouped ? n.replace(/\B(?=(\d{3})+(?!\d))/g, ",") : n
        return valueParts.before + valueParts.sign + digits + valueParts.after
    }

    // Starts when the results come into view; a value that changes while on screen is shown straight away.
    function reveal() {
        countUp.stop()
        if (Theme.animate && valueParts && valueParts.number !== 0)
            countUp.start()
        else
            countProgress = 1
        if (badgePill.visible && Theme.animate)
            badgePop.restart()
    }
    onVisibleChanged: if (visible) reveal()
    Component.onCompleted: if (visible) reveal()

    NumberAnimation {
        id: countUp
        target: header
        property: "countProgress"
        from: 0
        to: 1
        duration: Theme.motionCountUp
        easing.type: Easing.OutCubic
    }

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 40
    radius: Theme.radiusLarge
    // A soft glow of the score's colour from the top; stronger for a new best.
    gradient: Gradient {
        GradientStop { position: 0; color: Qt.tint(Theme.surface, Theme.tint(header.valueColor, header.highlight ? 0.16 : 0.08)) }
        GradientStop { position: 1; color: Theme.surface }
    }
    border.color: highlight ? Theme.accent : Theme.border
    border.width: highlight ? 2 : 1

    ColumnLayout {
        id: column
        anchors.centerIn: parent
        width: parent.width - 32
        spacing: 4

        Rectangle {
            id: badgePill
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 4
            visible: header.badge !== ""
            implicitHeight: 28
            implicitWidth: badgeLabel.implicitWidth + 24
            radius: height / 2
            color: Theme.tint(Theme.accent, 0.18)
            border.color: Theme.tint(Theme.accent, 0.35)
            Label {
                id: badgeLabel
                anchors.centerIn: parent
                text: header.badge
                color: Theme.accent
                font.pixelSize: Theme.fontBodySmall
                font.bold: true
            }
            // A quick pop: a touch past full size, then settling.
            SequentialAnimation {
                id: badgePop
                NumberAnimation { target: badgePill; property: "scale"; from: 0.6; to: 1.08; duration: 130; easing.type: Easing.OutCubic }
                NumberAnimation { target: badgePill; property: "scale"; to: 1; duration: 70; easing.type: Easing.InOutQuad }
            }
            onVisibleChanged: if (visible && header.visible && Theme.animate) badgePop.restart()
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: header.label
            color: Theme.textMuted
            font.pixelSize: Theme.fontBody
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: header.shownValue
            color: header.valueColor
            font.pixelSize: Theme.fontDisplay
            font.bold: true
            font.letterSpacing: Theme.displaySpacing
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 32
        }
        Label {
            Layout.fillWidth: true
            visible: header.caption !== ""
            horizontalAlignment: Text.AlignHCenter
            text: header.caption
            color: Theme.textMuted
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
        }
    }
}
