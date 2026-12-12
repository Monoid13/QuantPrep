import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: bar
    property real timeLeft: 0
    property real total: 1
    readonly property bool urgent: timeLeft <= Math.min(10, total * 0.15)

    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        Label {
            text: "Time left"
            color: Theme.textMuted
            font.pixelSize: 13
        }
        Item { Layout.fillWidth: true }
        Label {
            text: Theme.clock(bar.timeLeft)
            color: bar.urgent ? Theme.danger : Theme.text
            font.pixelSize: 18
            font.bold: true
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 6
        radius: 3
        color: Theme.surfaceHigh
        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, bar.timeLeft / Math.max(1, bar.total)))
            height: parent.height
            radius: 3
            color: bar.urgent ? Theme.danger : Theme.accent
            Behavior on width { enabled: Theme.animate; NumberAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
            Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium } }
        }
    }
}
