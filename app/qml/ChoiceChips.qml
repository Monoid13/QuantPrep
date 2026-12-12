import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A wrapping row of Material filter chips; one is selected at a time.
Flow {
    id: chips
    property var model: []
    property int currentIndex: -1
    signal activated(int index)

    Layout.fillWidth: true
    spacing: 8

    Repeater {
        model: chips.model
        AbstractButton {
            id: chip
            required property int index
            required property var modelData
            readonly property bool selected: index === chips.currentIndex
            // 36 px chip in a 48 px touch target.
            implicitHeight: Theme.tapTarget
            implicitWidth: chipLabel.implicitWidth + 32
            focusPolicy: Qt.NoFocus
            Accessible.name: String(modelData)
            Accessible.checkable: true
            Accessible.checked: selected
            onClicked: {
                // The owner's binding usually follows the choice; set it here only if it did not, so a
                // currentIndex bound to a setting keeps tracking it (e.g. Restore standard settings).
                chips.activated(index)
                if (chips.currentIndex !== index)
                    chips.currentIndex = index
            }

            background: Rectangle {
                y: (chip.height - height) / 2
                width: chip.width
                height: 36
                radius: 8
                color: chip.selected ? Theme.tint(Theme.accent, 0.18) : (chip.down ? Theme.surfaceHigh : "transparent")
                border.width: 1
                border.color: chip.selected ? Theme.tint(Theme.accent, 0.5) : Theme.border
                Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
                Behavior on border.color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
            }
            contentItem: Label {
                id: chipLabel
                text: (chip.selected ? "✓ " : "") + chip.modelData
                color: chip.selected ? Theme.accent : Theme.text
                Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
                font.pixelSize: Theme.fontBody
                font.bold: chip.selected
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
