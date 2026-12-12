import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    default property alias content: column.data
    property string title: ""
    property int spacing: 10

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 32
    radius: Theme.radius
    // A gentle tonal fade from the top gives the card a little lift without a shadow.
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.surfaceTop }
        GradientStop { position: Math.min(1, 120 / Math.max(1, card.height)); color: Theme.surface }
    }
    border.color: Theme.border

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: card.spacing

        Label {
            visible: card.title !== ""
            text: card.title
            color: Theme.textMuted
            font.pixelSize: Theme.fontLabel
            font.bold: true
            font.letterSpacing: Theme.labelSpacing
            font.capitalization: Font.AllUppercase
        }
    }
}
