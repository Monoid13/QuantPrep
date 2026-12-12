import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scrollable page body. Keeps side gutters on phones and centres a readable column on wide screens.
Flickable {
    id: flick
    default property alias content: column.data
    property int spacing: 12
    property real extraBottom: 0

    contentWidth: width
    contentHeight: column.implicitHeight + Theme.gutter + 8 + extraBottom
    clip: true
    ScrollIndicator.vertical: ScrollIndicator {}

    // Glides back to the top (tapping the selected tab in the navigation bar).
    function scrollToTop() {
        flick.cancelFlick()
        toTop.restart()
    }

    NumberAnimation {
        id: toTop
        target: flick
        property: "contentY"
        to: flick.originY
        duration: Theme.reduceMotion ? 0 : 250
        easing.type: Easing.OutCubic
    }

    ColumnLayout {
        id: column
        width: Math.min(flick.width - Theme.gutter * 2, Theme.maxContentWidth)
        x: (flick.width - width) / 2
        y: 8
        spacing: flick.spacing
    }
}
