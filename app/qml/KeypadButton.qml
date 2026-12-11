import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: key
    property string label: ""
    property bool emphasised: false
    // Filled with the accent colour, for a submit key.
    property bool primary: false
    signal tapped()

    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.minimumHeight: 40
    Layout.preferredHeight: 56
    implicitWidth: 80
    radius: 12
    color: primary ? (area.pressed ? Qt.darker(Theme.accent, 1.2) : Theme.accent)
                   : area.pressed ? Theme.border : (emphasised ? Theme.surfaceHigh : Theme.surface)
    border.color: Theme.border

    Label {
        anchors.centerIn: parent
        text: key.label
        color: key.primary ? Theme.accentText : Theme.text
        font.pixelSize: key.label.length > 2 ? Math.max(15, Math.min(20, key.height * 0.3))
                                             : Math.max(20, Math.min(30, key.height * 0.42))
        font.bold: !key.emphasised
    }

    MouseArea {
        id: area
        anchors.fill: parent
        // Fire on press rather than release: speed matters in timed drills.
        onPressed: key.tapped()
    }
}
