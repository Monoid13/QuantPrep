import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A scrolling page body with the screen's main actions pinned to the bottom, so Start (or Play again) is
// always in reach without scrolling. The secondary action sits on the left, the primary on the right.
Item {
    id: scaffold
    default property alias content: body.content
    property alias spacing: body.spacing
    readonly property alias flickable: body

    property string primaryText: ""
    property bool primaryEnabled: true
    property string secondaryText: ""

    signal primaryClicked()
    signal secondaryClicked()

    function scrollToTop() {
        body.scrollToTop()
    }

    PageColumn {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: bar.visible ? bar.top : parent.bottom
    }

    Rectangle {
        id: bar
        visible: scaffold.primaryText !== "" || scaffold.secondaryText !== ""
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        implicitHeight: 76
        height: visible ? implicitHeight : 0
        color: Theme.background

        // A hairline while there is more to scroll to above the buttons.
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: Theme.border
            visible: body.contentY + body.height < body.contentHeight - 1
        }

        RowLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
            spacing: 12

            // Equal halves for short labels; a longer label gets the room it needs.
            AccentButton {
                objectName: "secondaryAction"
                visible: scaffold.secondaryText !== ""
                Layout.preferredWidth: Math.max(160, implicitWidth)
                variant: "tonal"
                focusPolicy: Qt.NoFocus
                text: scaffold.secondaryText
                onClicked: scaffold.secondaryClicked()
            }
            AccentButton {
                objectName: "primaryAction"
                visible: scaffold.primaryText !== ""
                Layout.preferredWidth: Math.max(160, implicitWidth)
                enabled: scaffold.primaryEnabled
                focusPolicy: Qt.NoFocus
                text: scaffold.primaryText
                onClicked: scaffold.primaryClicked()
            }
        }
    }
}
