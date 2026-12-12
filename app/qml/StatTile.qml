import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: tile
    property string label: ""
    property string value: ""
    property color valueColor: Theme.text

    Layout.fillWidth: true
    implicitHeight: 64
    implicitWidth: 90
    radius: Theme.radiusSmall
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.surfaceTop }
        GradientStop { position: 1; color: Theme.surface }
    }
    border.color: Theme.border

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 12
        spacing: 2
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: tile.value
            color: tile.valueColor
            font.pixelSize: 20
            font.bold: true
            font.letterSpacing: Theme.headingSpacing
            elide: Text.ElideRight
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: tile.label
            color: Theme.textMuted
            font.pixelSize: 11
            elide: Text.ElideRight
        }
    }
}
