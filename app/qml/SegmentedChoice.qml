import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A Material segmented button: equal segments in one pill, the selected one tinted with a tick.
Rectangle {
    id: segmented
    property var model: []
    property int currentIndex: 0
    signal activated(int index)

    Layout.fillWidth: true
    implicitHeight: 44
    radius: height / 2
    color: "transparent"
    border.color: Theme.border
    clip: true

    Row {
        anchors.fill: parent
        Repeater {
            model: segmented.model
            AbstractButton {
                id: segment
                required property int index
                required property var modelData
                readonly property bool selected: index === segmented.currentIndex
                width: segmented.width / Math.max(1, segmented.model.length)
                height: segmented.height
                focusPolicy: Qt.NoFocus
                Accessible.name: String(modelData)
                Accessible.checkable: true
                Accessible.checked: selected
                onClicked: {
                    // The owner's binding usually follows the choice; set it here only if it did not, so a
                    // currentIndex bound to a setting keeps tracking it when that setting changes elsewhere.
                    segmented.activated(index)
                    if (segmented.currentIndex !== index)
                        segmented.currentIndex = index
                }

                background: Item {
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 1
                        // Round only the outer ends of the pill.
                        topLeftRadius: segment.index === 0 ? Math.max(0, height / 2) : 0
                        bottomLeftRadius: segment.index === 0 ? Math.max(0, height / 2) : 0
                        topRightRadius: segment.index === segmented.model.length - 1 ? Math.max(0, height / 2) : 0
                        bottomRightRadius: segment.index === segmented.model.length - 1 ? Math.max(0, height / 2) : 0
                        color: segment.selected ? Theme.tint(Theme.accent, 0.18)
                                                : segment.down ? Theme.surfaceHigh : "transparent"
                        Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
                    }
                    Rectangle {
                        visible: segment.index > 0
                        width: 1
                        height: parent.height
                        color: Theme.border
                    }
                }
                contentItem: Label {
                    text: (segment.selected ? "✓ " : "") + segment.modelData
                    color: segment.selected ? Theme.accent : Theme.text
                    Behavior on color { enabled: Theme.animate; ColorAnimation { duration: Theme.motionMedium; easing.type: Easing.OutCubic } }
                    font.pixelSize: Theme.fontBody
                    font.bold: segment.selected
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }
        }
    }
}
