import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Memory games in the style of game-based assessments: remember lit squares on a grid, or a string of
// digits. Each success makes the next round longer; three mistakes end the game.
Page {
    id: page
    title: "Memory"
    background: Rectangle { color: Theme.background }

    property string mode: "grid"   // "grid" or "digits"
    property string phase: "setup" // "setup", "show", "recall", "feedback", "over"
    property int length: 3         // squares or digits this round
    property int lives: 3
    property int best: 0           // longest length recalled correctly
    property bool newBest: false
    property bool lastCorrect: false

    // Grid round
    readonly property int gridSize: 8   // always 8 × 8
    property var targets: []       // cell indices
    property var tapped: []
    property int wrongCell: -1

    // Digit round
    property string digits: ""
    property int shownDigit: -1    // index of the digit on screen, -1 between digits
    property string typed: ""

    readonly property string statsKey: mode === "grid" ? "memory-grid" : "memory-digits"

    function handleBack() {
        if (phase !== "setup" && phase !== "over") {
            stopAll()
            saveBest() // leaving early still counts what you reached
            phase = "setup"
            return true
        }
        return false
    }

    // Records the game's best length, once, and only if at least one round was right.
    property bool saved: false
    function saveBest() {
        if (saved || best <= 0)
            return
        saved = true
        newBest = StatsStore.record(statsKey, best, {})
    }

    function stopAll() {
        showTimer.stop()
        digitTimer.stop()
        feedbackTimer.stop()
    }

    function begin() {
        stopAll()
        lives = 3
        best = 0
        newBest = false
        saved = false
        length = mode === "grid" ? 3 : 4
        nextRound()
    }

    function nextRound() {
        if (mode === "grid") {
            const cells = []
            for (let i = 0; i < gridSize * gridSize; ++i)
                cells.push(i)
            for (let i = cells.length - 1; i > 0; --i) {
                const j = Math.floor(Math.random() * (i + 1))
                const t = cells[i]; cells[i] = cells[j]; cells[j] = t
            }
            targets = cells.slice(0, Math.min(length, cells.length - 1))
            tapped = []
            wrongCell = -1
            phase = "show"
            showTimer.interval = 900 + 220 * targets.length
            showTimer.restart()
        } else {
            let d = ""
            for (let i = 0; i < length; ++i)
                d += String(Math.floor(Math.random() * 10))
            digits = d
            typed = ""
            shownDigit = -1
            phase = "show"
            digitTimer.step = 0
            digitTimer.interval = 200 // a round cut short mid-digit left it at 700
            digitTimer.restart()
        }
    }

    function finishRound(correct) {
        lastCorrect = correct
        if (correct) {
            best = Math.max(best, length)
            ++length
        } else {
            --lives
        }
        phase = "feedback"
        feedbackTimer.restart()
    }

    function afterFeedback() {
        if (lives <= 0) {
            phase = "over"
            saveBest()
            return
        }
        nextRound()
    }

    function tapCell(i) {
        if (phase !== "recall" || tapped.indexOf(i) >= 0)
            return
        if (targets.indexOf(i) < 0) {
            wrongCell = i
            finishRound(false)
            return
        }
        tapped = tapped.concat([i])
        if (tapped.length === targets.length)
            finishRound(true)
    }

    function typeKey(key) {
        if (phase !== "recall")
            return
        if (key === "back")
            typed = typed.slice(0, -1)
        else if (key === "clear")
            typed = ""
        else if (typed.length < digits.length)
            typed += key
        if (typed.length === digits.length)
            finishRound(typed === digits)
    }

    Timer {
        id: showTimer
        onTriggered: page.phase = "recall"
    }
    // Digits appear one at a time: 700 ms on, 200 ms gap.
    Timer {
        id: digitTimer
        property int step: 0
        interval: 200
        repeat: true
        onTriggered: {
            if (page.shownDigit >= 0) {
                page.shownDigit = -1
                interval = 200
                if (step >= page.digits.length) {
                    stop()
                    page.phase = "recall"
                }
                return
            }
            page.shownDigit = step
            ++step
            interval = 700
        }
    }
    Timer {
        id: feedbackTimer
        interval: 1100
        onTriggered: page.afterFeedback()
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.mode !== "digits" || page.phase !== "recall")
            return
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            page.typeKey(String(event.key - Qt.Key_0))
        else if (event.key === Qt.Key_Backspace)
            page.typeKey("back")
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: page.phase === "setup" ? 0 : page.phase === "over" ? 2 : 1

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "Short-term memory under time pressure, as in game-based trading assessments. "
                      + "Each round you get right makes the next one longer. Three mistakes and it's over."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }
            SectionCard {
                title: "Game"
                spacing: 8
                Repeater {
                    model: [
                        { id: "grid", name: "Grid", about: "Squares light up on an 8 × 8 grid for a moment. Tap them all once they go dark." },
                        { id: "digits", name: "Digit span", about: "Digits flash one at a time. Type them back in order." }
                    ]
                    Rectangle {
                        required property var modelData
                        readonly property bool selected: page.mode === modelData.id
                        Layout.fillWidth: true
                        implicitHeight: modeText.implicitHeight + 20
                        radius: 12
                        color: selected ? Theme.tint(Theme.accent, 0.12) : Theme.surfaceHigh
                        border.color: selected ? Theme.accent : Theme.border
                        border.width: selected ? 2 : 1
                        ColumnLayout {
                            id: modeText
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.margins: 12
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Label { Layout.fillWidth: true; text: modelData.name; font.bold: true; font.pixelSize: 16 }
                                Label {
                                    readonly property string key: modelData.id === "grid" ? "memory-grid" : "memory-digits"
                                    text: { StatsStore.revision; return StatsStore.hasScores(key) ? "Best " + StatsStore.best(key).toFixed(0) : "" }
                                    color: Theme.accent
                                    font.bold: true
                                    font.pixelSize: 13
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.about
                                color: Theme.textMuted
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: page.mode = modelData.id
                        }
                    }
                }
            }
            AccentButton {
                text: "Start"
                onClicked: page.begin()
            }
        }

        // ---- Playing ----
        Item {
            id: play
            ColumnLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 8
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: (page.mode === "grid" ? "Squares: " : "Digits: ") + page.length
                        color: Theme.textMuted
                    }
                    Item { Layout.fillWidth: true }
                    Label { text: "Best " + page.best; color: Theme.accent; font.bold: true }
                    Label {
                        Layout.leftMargin: 12
                        text: "♥".repeat(page.lives) + "♡".repeat(Math.max(0, 3 - page.lives))
                        color: Theme.danger
                        font.pixelSize: 18
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: page.phase === "show" ? "Remember…"
                          : page.phase === "recall" ? (page.mode === "grid" ? "Tap the squares (" + page.tapped.length + " / " + page.targets.length + ")"
                                                                            : "Type the digits")
                          : page.lastCorrect ? "Correct!" : "Not quite"
                    color: page.phase === "feedback" ? (page.lastCorrect ? Theme.accent : Theme.danger) : Theme.text
                    font.pixelSize: 18
                    font.bold: true
                }

                // Grid
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: page.mode === "grid"
                    GridLayout {
                        id: grid
                        readonly property real side: Math.min(parent.width, parent.height)
                        width: side
                        height: side
                        anchors.centerIn: parent
                        columns: page.gridSize
                        rowSpacing: 5
                        columnSpacing: 5
                        Repeater {
                            model: page.gridSize * page.gridSize
                            Rectangle {
                                required property int index
                                readonly property bool target: page.targets.indexOf(index) >= 0
                                readonly property bool lit: (page.phase === "show" && target)
                                                            || page.tapped.indexOf(index) >= 0
                                                            || (page.phase === "feedback" && target)
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 6
                                color: index === page.wrongCell ? Theme.danger
                                       : lit ? (page.phase === "feedback" && page.tapped.indexOf(index) < 0 ? Theme.tint(Theme.accent, 0.4) : Theme.accent)
                                       : Theme.surface
                                border.color: Theme.border
                                Behavior on color { ColorAnimation { duration: 90 } }
                                MouseArea {
                                    anchors.fill: parent
                                    onPressed: page.tapCell(index)
                                }
                            }
                        }
                    }
                }

                // Digits
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: page.mode === "digits"
                    spacing: 10
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Label {
                            anchors.centerIn: parent
                            text: page.phase === "show" ? (page.shownDigit >= 0 ? page.digits[page.shownDigit] : "")
                                  : page.phase === "feedback" ? page.digits
                                  : page.typed.replace(/(.)/g, "$1 ").trim() + (page.typed.length < page.digits.length ? " _" : "")
                            font.pixelSize: page.phase === "show" ? 96 : 34
                            font.bold: true
                            font.letterSpacing: 2
                            color: page.phase === "feedback" ? (page.lastCorrect ? Theme.accent : Theme.danger) : Theme.text
                        }
                    }
                    NumericKeypad {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 480
                        Layout.preferredHeight: Math.max(200, Math.min(300, play.height * 0.42))
                        Layout.alignment: Qt.AlignHCenter
                        enabled: page.phase === "recall"
                        opacity: enabled ? 1 : 0.4
                        onKeyTapped: (key) => page.typeKey(key)
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: page.mode === "grid" ? "Most squares remembered" : "Longest digit span"
                value: page.best
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "Best " + (StatsStore.revision, StatsStore.best(page.statsKey).toFixed(0))
            }
            Label {
                Layout.fillWidth: true
                text: page.mode === "grid"
                      ? "Tip: group the squares into shapes or lines rather than remembering them one by one."
                      : "Most people hold about 7 digits. Chunking (3-4-3, like a phone number) gets you further."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.accent }] }
                }
            }
            AccentButton {
                text: "Play again"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Change game"
                onClicked: page.phase = "setup"
            }
        }
    }
}
