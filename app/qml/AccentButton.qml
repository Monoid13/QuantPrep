import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A Material 3 button: "filled" (default), "tonal" (tinted fill), "outlined" or "text".
// `outlined: true` still selects the outlined variant. Buttons used while a game is running should set
// `focusPolicy: Qt.NoFocus` so the keyboard keeps going to the page.
AbstractButton {
    id: control
    property color fill: Theme.accent
    property color textColor: Theme.accentText
    property color outlineTextColor: Theme.text
    property bool outlined: false
    property string variant: outlined ? "outlined" : "filled"
    // Pill-shaped by default.
    property real cornerRadius: Math.min(height / 2, 26)

    readonly property color labelColor: !enabled ? Theme.textMuted
                                       : variant === "filled" ? textColor
                                       : variant === "outlined" ? outlineTextColor
                                       : fill

    implicitHeight: variant === "text" ? 40 : 52
    implicitWidth: Math.max(variant === "text" ? 64 : 120, label.implicitWidth + (variant === "text" ? 24 : 40))
    horizontalPadding: variant === "text" ? 12 : 16
    Layout.fillWidth: true
    font.pixelSize: 16
    font.bold: true

    background: Rectangle {
        radius: control.cornerRadius
        color: control.variant === "filled" ? (control.enabled ? control.fill : Theme.surfaceHigh)
             : control.variant === "tonal" ? (control.enabled ? Theme.tint(control.fill, 0.18) : Theme.surfaceHigh)
             : "transparent"
        border.width: control.variant === "outlined" ? 1 : 0
        border.color: Theme.border

        // Pressed state: a light layer in the label's colour.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.labelColor
            opacity: control.down ? 0.12 : 0
            Behavior on opacity { enabled: Theme.animate; NumberAnimation { duration: Theme.motionFast; easing.type: Easing.OutCubic } }
        }
    }

    contentItem: Label {
        id: label
        text: control.text
        font: control.font
        color: control.labelColor
        // Long labels on narrow buttons shrink a little before they are cut off.
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: Math.min(control.font.pixelSize, 13)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
