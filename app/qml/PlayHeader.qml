import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The strip along the top of a running game: progress, the clock, the score and End, with a thin bar
// underneath for the time left (or the progress when the game is untimed).
ColumnLayout {
    id: playHeader
    default property alias extras: extraRow.data
    property string progressText: ""
    property real timeLeft: 0
    property real timeTotal: 0
    // 0..1, used for the bar when the game has no clock; negative hides the bar.
    property real progress: -1
    property string scoreLabel: ""
    property string scoreText: ""
    property color scoreColor: Theme.accent
    property bool endVisible: true
    property bool endEnabled: true

    readonly property bool timed: timeTotal > 0
    readonly property bool urgent: timed && timeLeft <= Math.min(10, timeTotal * 0.15)

    signal endClicked()

    Layout.fillWidth: true
    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        // The text's natural width. An eliding Label's own implicitWidth does not always grow back when its
        // text gets longer ("#9" to "#10"), so it is measured separately.
        TextMetrics {
            id: progressMetrics
            font: progressLabel.font
            text: playHeader.progressText
        }
        Label {
            id: progressLabel
            // Never wider than its text, but gives way (elided) when the row is short of room.
            Layout.fillWidth: true
            Layout.maximumWidth: Math.ceil(progressMetrics.advanceWidth) + 1
            visible: playHeader.progressText !== ""
            text: playHeader.progressText
            color: Theme.textMuted
            font.pixelSize: Theme.fontBodySmall
            elide: Text.ElideRight
        }
        Label {
            visible: playHeader.timed
            text: Theme.clock(playHeader.timeLeft)
            color: playHeader.urgent ? Theme.danger : Theme.text
            font.pixelSize: 18
            font.bold: true
        }
        Item { Layout.fillWidth: true }
        RowLayout {
            id: extraRow
            spacing: 10
        }
        Label {
            visible: playHeader.scoreLabel !== "" && playHeader.scoreText !== ""
            text: playHeader.scoreLabel
            color: Theme.textMuted
            font.pixelSize: Theme.fontBodySmall
        }
        Label {
            visible: playHeader.scoreText !== ""
            text: playHeader.scoreText
            color: playHeader.scoreColor
            font.pixelSize: 20
            font.bold: true
        }
        AccentButton {
            visible: playHeader.endVisible
            enabled: playHeader.endEnabled
            Layout.fillWidth: false
            implicitHeight: 40
            variant: "text"
            fill: Theme.textMuted
            font.pixelSize: Theme.fontBody
            focusPolicy: Qt.NoFocus
            text: "End"
            onClicked: playHeader.endClicked()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        visible: playHeader.timed || playHeader.progress >= 0
        implicitHeight: 4
        radius: 2
        color: Theme.surfaceHigh
        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, playHeader.timed
                                                       ? playHeader.timeLeft / playHeader.timeTotal
                                                       : playHeader.progress))
            height: parent.height
            radius: 2
            color: playHeader.urgent ? Theme.danger : Theme.accent
            Behavior on width { enabled: Theme.animate; NumberAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
            Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium } }
        }
    }
}
