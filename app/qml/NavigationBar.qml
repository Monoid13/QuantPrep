import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The bottom navigation bar: one button per tab, the current one marked by a pill behind its icon.
// It is coloured down to the screen edge and keeps its buttons above the gesture or navigation bar.
Rectangle {
    id: bar
    // [{ name, glyph }]
    property var tabs: []
    property int currentIndex: 0
    property int barHeight: 80
    signal selected(int index)

    implicitHeight: barHeight + DeviceInsets.bottom
    color: Theme.surface

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.border
    }

    // On wide screens the buttons stay together in the middle.
    RowLayout {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: (DeviceInsets.left - DeviceInsets.right) / 2
        anchors.top: parent.top
        width: Math.min(parent.width - DeviceInsets.left - DeviceInsets.right, bar.tabs.length * 168)
        height: bar.barHeight
        spacing: 0

        Repeater {
            model: bar.tabs

            AbstractButton {
                id: tab
                required property var modelData
                required property int index
                readonly property bool current: index === bar.currentIndex

                Layout.fillWidth: true
                Layout.fillHeight: true
                onClicked: bar.selected(index)

                contentItem: Item {
                    Column {
                        anchors.centerIn: parent
                        spacing: bar.barHeight >= 72 ? 4 : 2

                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 64
                            height: 32
                            radius: 16
                            color: tab.current ? Theme.tint(Theme.accent, 0.22)
                                               : tab.down ? Theme.surfaceHigh : "transparent"
                            Behavior on color { ColorAnimation { duration: 150 } }
                            Label {
                                anchors.centerIn: parent
                                text: tab.modelData.glyph
                                color: tab.current ? Theme.accent : Theme.textMuted
                                font.pixelSize: 18
                                font.bold: true
                            }
                        }
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: tab.modelData.name
                            color: tab.current ? Theme.text : Theme.textMuted
                            font.pixelSize: 12
                            font.bold: tab.current
                        }
                    }
                }
            }
        }
    }
}
