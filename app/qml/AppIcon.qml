import QtQuick
import QtQuick.Controls

// A rounded-square app icon: the glyph on a tinted tile, with an optional badge in the top-right corner.
Rectangle {
    id: icon
    property string glyph: ""
    property color tint: Theme.accent
    property string badge: ""
    property color badgeColor: Theme.danger
    property color badgeTextColor: Theme.highlightInk
    property int size: 56

    implicitWidth: size
    implicitHeight: size
    radius: Math.round(size * 0.3)
    color: Theme.tint(tint, 0.16)
    border.color: Theme.tint(tint, 0.28)

    Label {
        anchors.centerIn: parent
        text: icon.glyph
        color: icon.tint
        font.pixelSize: Math.round(icon.size * (icon.glyph.length > 3 ? 0.27 : icon.glyph.length > 2 ? 0.3
                                                : icon.glyph.length > 1 ? 0.36 : 0.43))
        font.bold: true
    }

    Rectangle {
        visible: icon.badge !== ""
        x: icon.width - width + 6
        y: -6
        height: 20
        width: Math.max(height, badgeLabel.implicitWidth + 12)
        radius: height / 2
        color: icon.badgeColor
        border.width: 2
        border.color: Theme.background
        Label {
            id: badgeLabel
            anchors.centerIn: parent
            text: icon.badge
            color: icon.badgeTextColor
            font.pixelSize: 11
            font.bold: true
        }
    }
}
