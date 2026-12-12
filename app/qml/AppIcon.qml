import QtQuick
import QtQuick.Controls

// A rounded-square app icon: the glyph on a tile shaded from its tint (lighter at the top, deeper at the bottom)
// with a faint light edge along the top, and an optional badge in the top-right corner.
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
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.tint(icon.tint, 0.26) }
        GradientStop { position: 1; color: Theme.tint(icon.tint, 0.11) }
    }
    border.color: Theme.tint(icon.tint, 0.32)

    // The soft highlight: a light hairline just inside the top half of the edge.
    Item {
        visible: icon.size >= 36
        x: 1
        y: 1
        width: icon.width - 2
        height: Math.round(icon.height * 0.45)
        clip: true
        Rectangle {
            width: parent.width
            height: icon.height - 2
            radius: icon.radius - 1
            color: "transparent"
            border.color: Theme.sheen
        }
    }

    Label {
        anchors.centerIn: parent
        text: icon.glyph
        color: icon.tint
        font.pixelSize: Math.round(icon.size * (icon.glyph.length > 3 ? 0.28 : icon.glyph.length > 2 ? 0.32
                                                : icon.glyph.length > 1 ? 0.38 : 0.46))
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
