import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QuantPrep

ApplicationWindow {
    id: window
    readonly property bool mobile: DeviceInsets.mobile

    // Phones and tablets always get the whole screen. On desktop (the Windows exe, macOS, Linux), open a
    // phone-shaped window that fits on the monitor; it can be resized or maximised, and pages then keep
    // their content in a centred column (Theme.maxContentWidth) while the backgrounds fill the window.
    // Sizes are in device-independent pixels: Qt applies the monitor's display scaling itself.
    width: mobile ? Screen.width : Math.min(440, Screen.desktopAvailableWidth)
    height: mobile ? Screen.height : Math.max(560, Math.min(900, Screen.desktopAvailableHeight - 64))
    minimumWidth: mobile ? 0 : 360
    minimumHeight: mobile ? 0 : 560
    visible: true
    title: "Toilet Trading"
    color: Theme.background
    // The bundled font (see main.cpp) has every symbol the app draws; controls inherit it.
    font.family: "DejaVu Sans"

    Material.theme: Material.Dark
    Material.accent: Theme.accent
    Material.primary: Theme.surface
    Material.background: Theme.background
    Material.foreground: Theme.text

    Component.onCompleted: DeviceInsets.attach(window)

    // The tabs of the bottom navigation bar; each is the root page of the stack while it is selected
    // (Practice is the home page below).
    readonly property var tabs: [
        { name: "Practice", glyph: "▦" },
        { name: "Study", glyph: "?", page: "QuestionBankPage" },
        { name: "Progress", glyph: "↗", page: "StatsPage" }
    ]
    property int currentTab: 0

    function openPage(name, properties) {
        stack.push(Qt.resolvedUrl(name + ".qml"), properties || {})
    }

    function selectTab(index) {
        // Tapping the tab you are on scrolls it back to the top.
        if (index === currentTab && stack.depth === 1) {
            const page = stack.currentItem
            if (page && page.scrollToTop)
                page.scrollToTop()
            return
        }
        currentTab = index
        stack.replace(null, index === 0 ? homePage : Qt.resolvedUrl(tabs[index].page + ".qml"), {}, StackView.Immediate)
    }

    // Returns false when there is nowhere to go back to: the Practice tab's own page with nothing open on it.
    function goBack() {
        // Also while it is still opening, so a second Back cannot open it twice.
        if (quitDialog.visible) {
            quitDialog.reject()
            return true
        }
        const page = stack.currentItem
        // Leaving a round that is still going asks first (Settings can turn this off).
        if (page && page.inGame === true && AppSettings.confirmQuit) {
            quitDialog.open()
            return true
        }
        if (page && page.handleBack && page.handleBack())
            return true
        if (stack.depth > 1) {
            stack.pop()
            return true
        }
        if (currentTab !== 0) {
            selectTab(0)
            return true
        }
        return false
    }

    // Android's system back button arrives as a close request: navigate back instead of exiting.
    // From Study or Progress it goes to Practice first.
    onClosing: (close) => {
        if (Qt.platform.os === "android" && goBack())
            close.accepted = false
    }

    header: ToolBar {
        // The top of the page glow (see PageBackground) continues up behind the title.
        Material.background: Theme.backgroundTop
        Material.elevation: 0
        // Keep the title clear of the status bar and any notch.
        implicitHeight: 56 + DeviceInsets.top

        // In a wide window the title and actions line up with the page's centred content column.
        RowLayout {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: DeviceInsets.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: (DeviceInsets.left - DeviceInsets.right) / 2
            width: Math.min(parent.width - 8 - DeviceInsets.left - DeviceInsets.right, Theme.maxContentWidth + 24)
            spacing: 0

            ToolButton {
                visible: stack.depth > 1
                text: "‹"
                font.pixelSize: 32
                onClicked: window.goBack()
            }
            Label {
                Layout.fillWidth: true
                leftPadding: stack.depth > 1 ? 0 : 12
                text: stack.currentItem ? stack.currentItem.title : ""
                font.pixelSize: Theme.fontAppBar
                font.bold: true
                font.letterSpacing: Theme.headingSpacing
                elide: Text.ElideRight
            }
            // Pages can put actions here with `property Component headerActions`.
            Loader {
                sourceComponent: stack.currentItem && stack.currentItem.headerActions
                                 ? stack.currentItem.headerActions : null
            }
            ToolButton {
                visible: stack.depth === 1
                text: "⚙"
                font.pixelSize: 22
                Accessible.name: "Settings"
                onClicked: window.openPage("SettingsPage")
            }
        }
    }

    // Asked before Back leaves a running game. The game carries on underneath while it is open.
    Dialog {
        id: quitDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        // A fixed width: sizing it from its own text loops the Material dialog's height.
        readonly property real textWidth: Math.min(window.width - 48, 360) - 48
        width: textWidth + leftPadding + rightPadding
        modal: true
        // Takes the keyboard while open, so Escape is Keep playing.
        focus: true
        title: "Leave this round?"
        Label {
            width: quitDialog.textWidth
            wrapMode: Text.WordWrap
            // A page can say what leaving costs with `quitMessage` (Memory keeps the best so far).
            text: stack.currentItem && stack.currentItem.quitMessage
                  ? stack.currentItem.quitMessage
                  : "This round won't be scored, and the game doesn't pause while this is open."
        }
        footer: DialogButtonBox {
            Button {
                text: "Keep playing"
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            Button {
                text: "Leave"
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
        // Leave ends the round the way the page's own Back does; the page stays open on its set-up.
        onAccepted: {
            const page = stack.currentItem
            if (page && page.handleBack)
                page.handleBack()
        }
        // The round can end underneath (the clock ran out): there is nothing left to leave.
        Connections {
            target: stack.currentItem
            ignoreUnknownSignals: true
            function onInGameChanged() {
                if (quitDialog.visible && !stack.currentItem.inGame)
                    quitDialog.close()
            }
        }
        // The page takes the keyboard again, so typed answers keep reaching the game.
        onClosed: {
            if (stack.currentItem)
                stack.currentItem.forceActiveFocus()
        }
    }

    StackView {
        id: stack
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: navBar.visible ? navBar.top : parent.bottom
        // Keep content above the navigation / gesture bar.
        anchors.bottomMargin: navBar.visible ? 0 : DeviceInsets.bottom
        anchors.leftMargin: DeviceInsets.left
        anchors.rightMargin: DeviceInsets.right
        initialItem: homePage

        // A page opening glides in from the right and fades up over the one it covers; going back reverses it.
        // Tabs switch instantly. Settings › Reduce motion makes these instant too (zero durations).
        pushEnter: Transition {
            NumberAnimation { property: "x"; from: stack.width * 0.08; to: 0; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
        }
        pushExit: Transition {
            PauseAnimation { duration: Theme.motionMedium }
        }
        popEnter: Transition {
            PauseAnimation { duration: Theme.motionMedium }
        }
        popExit: Transition {
            NumberAnimation { property: "x"; from: 0; to: stack.width * 0.08; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
        }
    }

    // The stack owns pages made from a component, so switching tabs frees them.
    Component {
        id: homePage
        HomePage {}
    }

    // Shown on the three top-level pages only; pages opened from them get the whole height.
    NavigationBar {
        id: navBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: stack.depth === 1
        barHeight: window.height < 520 ? 64 : 80
        tabs: window.tabs
        currentIndex: window.currentTab
        onSelected: (index) => window.selectTab(index)
    }
}
