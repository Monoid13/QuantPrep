import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: header
    property string label: "Score"
    property string value: ""
    property string caption: ""
    property bool highlight: false
    // A pill above the score, e.g. a new personal best.
    property string badge: highlight ? "★ New personal best" : ""
    property color valueColor: Theme.accent

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 40
    radius: Theme.radius
    color: Theme.surface
    border.color: highlight ? Theme.accent : Theme.border
    border.width: highlight ? 2 : 1

    ColumnLayout {
        id: column
        anchors.centerIn: parent
        width: parent.width - 32
        spacing: 4

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 4
            visible: header.badge !== ""
            implicitHeight: 28
            implicitWidth: badgeLabel.implicitWidth + 24
            radius: height / 2
            color: Theme.tint(Theme.accent, 0.18)
            Label {
                id: badgeLabel
                anchors.centerIn: parent
                text: header.badge
                color: Theme.accent
                font.pixelSize: Theme.fontBodySmall
                font.bold: true
            }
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
            text: header.value
            color: header.valueColor
            font.pixelSize: Theme.fontDisplay
            font.bold: true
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
