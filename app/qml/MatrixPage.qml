import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Pattern Matrix: find the rule in a 3 × 3 grid of figures and pick the missing one.
Page {
    id: page
    title: "Pattern Matrix"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: "matrix"
    // After a wrong answer the puzzle stays up with the right answer in green, and input is locked briefly.
    readonly property bool reviewing: cooldown.running
    readonly property bool inGame: game.running
    // The puzzle on screen: the one just answered while reviewing it.
    readonly property var current: game.puzzle(page.reviewing ? game.index - 1 : game.index)

    function handleBack() {
        if (game.running) {
            cooldown.stop()
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        cooldown.stop()
        game.start()
        page.forceActiveFocus()
    }

    function choose(i) {
        if (game.running && !reviewing)
            game.choose(i)
    }

    function skip() {
        if (game.running && !reviewing)
            game.skip()
    }

    MatrixGame {
        id: game
        onAnswered: (verdict) => {
            feedbackFlash.color = verdict === "correct" ? Theme.accent : verdict === "wrong" ? Theme.danger : Theme.textMuted
            flash.restart()
            if (verdict === "wrong")
                cooldown.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            correct: correct, wrong: wrong, skipped: skipped, seconds: elapsedSeconds
        })
    }

    Timer {
        id: cooldown
        interval: 1200
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        // 1-5 or A-E pick a choice; Space or Tab skips.
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_5)
            page.choose(event.key - Qt.Key_1)
        else if (event.key >= Qt.Key_A && event.key <= Qt.Key_E)
            page.choose(event.key - Qt.Key_A)
        else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Space)
            page.skip()
        else if (event.key === Qt.Key_Escape)
            game.stop()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        // Keep the last mistake on screen before the results.
        currentIndex: game.running || (game.finished && page.reviewing) ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "matrix"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / " + game.total
                description: "15 picture puzzles in 10 minutes, like the abstract-reasoning tests in online assessments. "
                             + "Each is a 3 × 3 grid of figures with the last one missing: work out the rules and pick "
                             + "it from five. Five puzzles at each of three levels."
            }

            SectionCard {
                title: "How the puzzles work"
                Repeater {
                    model: [
                        "A figure has a shape, a number of copies (1 to 4), a fill (solid, outline or striped) and a colour. Triangles can also point different ways.",
                        "Each of these follows its own rule along the rows or down the columns, and the rest stay the same.",
                        "Rules: the same along each row (or column); one of each in every row and column; going up or down by one; turning 90° at a time; or the third being the sum of the first two.",
                        "Level 1 changes one thing, level 2 two and level 3 three. Every puzzle has exactly one answer that fits all the rules."
                    ]
                    Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "•  " + modelData
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }

            SectionCard {
                title: "Scoring"
                Label {
                    Layout.fillWidth: true
                    text: "One point per right answer; no penalty for wrong ones or skips. After a mistake the right "
                          + "answer shows in green for a moment, and the results go through each one with its rules."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Playing ----
        Item {
            id: play
            readonly property bool wide: width > height * 1.2
            // The 3 × 3 board: as big as fits next to (landscape) or above (portrait) the choices.
            readonly property real boardSide: wide ? Math.min(height - 112, width * 0.46)
                                                   : Math.min(width - 2 * Theme.gutter, height * 0.48)

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                spacing: 8

                PlayHeader {
                    progressText: "Q " + Math.min(game.index + (page.reviewing ? 0 : 1), game.total) + " / " + game.total
                    timeLeft: game.timeLeft
                    timeTotal: game.durationSeconds
                    endEnabled: game.running
                    onEndClicked: game.stop()
                    Label { text: "✓ " + game.correct; color: Theme.accent; font.bold: true }
                    Label { text: "✕ " + game.wrong; color: Theme.danger; font.bold: true }
                    Label { text: "» " + game.skipped; color: Theme.textMuted; font.bold: true }
                }

                Label {
                    Layout.fillWidth: true
                    text: page.reviewing ? "Not quite: the right answer is in green"
                                         : page.current.tier !== undefined ? "LEVEL " + page.current.tier : ""
                    color: page.reviewing ? Theme.danger : Theme.orange
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideRight
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    columns: play.wide ? 2 : 1
                    columnSpacing: 20
                    rowSpacing: 10

                    // The board.
                    Rectangle {
                        id: board
                        Layout.alignment: play.wide ? Qt.AlignTop : Qt.AlignHCenter
                        implicitWidth: play.boardSide
                        implicitHeight: play.boardSide
                        radius: Theme.radius
                        color: Theme.surfaceHigh

                        Grid {
                            anchors.fill: parent
                            anchors.margins: 6
                            columns: 3
                            spacing: 6
                            Repeater {
                                model: 9
                                Rectangle {
                                    id: cell
                                    required property int index
                                    readonly property bool missing: index === 8
                                    readonly property var fig: missing ? (page.reviewing ? page.current.answer : undefined)
                                                                       : page.current.cells !== undefined ? page.current.cells[index] : undefined
                                    width: (board.width - 12 - 12) / 3
                                    height: width
                                    radius: 10
                                    color: Theme.surface
                                    border.color: missing && page.reviewing ? Theme.accent : Theme.border
                                    border.width: missing && page.reviewing ? 2 : 1
                                    Label {
                                        anchors.centerIn: parent
                                        visible: cell.missing && !page.reviewing
                                        text: "?"
                                        color: Theme.textMuted
                                        font.pixelSize: cell.height * 0.4
                                        font.bold: true
                                    }
                                    MatrixFigure {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        visible: cell.fig !== undefined
                                        shape: cell.fig ? cell.fig.shape : 0
                                        count: cell.fig ? cell.fig.count : 1
                                        fill: cell.fig ? cell.fig.fill : 0
                                        colourIndex: cell.fig ? cell.fig.colour : 0
                                        orientation: cell.fig ? cell.fig.orientation : 0
                                    }
                                }
                            }
                        }
                        // A tinted overlay flashes the verdict of the last answer.
                        Rectangle {
                            id: feedbackFlash
                            anchors.fill: parent
                            radius: parent.radius
                            opacity: 0
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.3 }
                            PauseAnimation { duration: 120 }
                            NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                        }
                    }

                    // Five choices, then Skip.
                    ColumnLayout {
                        id: answers
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.maximumWidth: 520
                        Layout.alignment: Qt.AlignHCenter | Qt.AlignTop
                        spacing: 8
                        readonly property int columns: width >= 420 ? 5 : 3

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            columns: answers.columns
                            rowSpacing: 8
                            columnSpacing: 8

                            Repeater {
                                model: page.current.choices !== undefined ? page.current.choices : []
                                AbstractButton {
                                    id: choice
                                    required property var modelData
                                    required property int index
                                    readonly property bool isAnswer: page.reviewing && index === game.lastCorrectIndex
                                    readonly property bool isGiven: page.reviewing && index === game.lastGivenIndex
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.minimumHeight: 52
                                    Layout.maximumHeight: 110
                                    focusPolicy: Qt.NoFocus
                                    onPressed: page.choose(index) // on press: speed matters
                                    background: Rectangle {
                                        radius: 12
                                        color: choice.isAnswer ? Theme.tint(Theme.accent, 0.22)
                                               : choice.isGiven ? Theme.tint(Theme.danger, 0.2)
                                               : choice.down ? Theme.border : Theme.surface
                                        border.color: choice.isAnswer ? Theme.accent : choice.isGiven ? Theme.danger : Theme.border
                                        border.width: choice.isAnswer || choice.isGiven ? 2 : 1
                                    }
                                    contentItem: Item {
                                        MatrixFigure {
                                            anchors.fill: parent
                                            anchors.margins: 6
                                            shape: choice.modelData.shape
                                            count: choice.modelData.count
                                            fill: choice.modelData.fill
                                            colourIndex: choice.modelData.colour
                                            orientation: choice.modelData.orientation
                                        }
                                        Rectangle {
                                            x: 4
                                            y: 4
                                            width: 20
                                            height: 20
                                            radius: 10
                                            color: Theme.tint(Theme.orange, 0.18)
                                            Label {
                                                anchors.centerIn: parent
                                                text: "ABCDE"[choice.index]
                                                color: Theme.orange
                                                font.bold: true
                                                font.pixelSize: 11
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        AccentButton {
                            Layout.fillWidth: true
                            implicitHeight: 44
                            outlined: true
                            font.pixelSize: 15
                            focusPolicy: Qt.NoFocus
                            text: "Skip"
                            enabled: !page.reviewing
                            onClicked: page.skip()
                        }
                    }
                }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: game.reset()

            ResultHeader {
                label: "Score out of " + game.total
                value: game.score
                highlight: page.newBest
                caption: StatsStore.revision >= 0 ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Correct"; value: game.correct; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: game.skipped }
                StatTile { label: "Time"; value: Theme.clock(game.elapsedSeconds) }
            }

            SectionCard {
                title: "By level"
                Repeater {
                    model: game.breakdown
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            text: modelData.name
                            elide: Text.ElideRight
                        }
                        Label {
                            text: modelData.wrong > 0 ? modelData.wrong + " wrong" : ""
                            color: Theme.danger
                            font.pixelSize: 12
                        }
                        Label {
                            Layout.preferredWidth: 52
                            horizontalAlignment: Text.AlignRight
                            text: modelData.correct + " / " + modelData.total
                            font.bold: true
                            color: modelData.correct === modelData.total ? Theme.accent : Theme.text
                        }
                    }
                }
            }

            SectionCard {
                title: "Review"
                visible: game.mistakes.length > 0
                spacing: 16
                Repeater {
                    model: game.mistakes
                    ColumnLayout {
                        id: mistake
                        required property var modelData
                        readonly property var puzzle: game.puzzle(modelData.index)
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            text: "Puzzle " + (mistake.modelData.index + 1) + "  ·  Level " + mistake.puzzle.tier
                            color: Theme.orange
                            font.pixelSize: 11
                            font.bold: true
                        }
                        RowLayout {
                            spacing: 14
                            // The grid with the answer filled in.
                            Grid {
                                columns: 3
                                spacing: 3
                                Repeater {
                                    model: 9
                                    Rectangle {
                                        id: small
                                        required property int index
                                        readonly property var fig: index === 8 ? mistake.puzzle.answer : mistake.puzzle.cells[index]
                                        width: 40
                                        height: 40
                                        radius: 6
                                        color: Theme.surfaceHigh
                                        border.color: index === 8 ? Theme.accent : Theme.border
                                        border.width: index === 8 ? 2 : 1
                                        MatrixFigure {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            shape: small.fig.shape
                                            count: small.fig.count
                                            fill: small.fig.fill
                                            colourIndex: small.fig.colour
                                            orientation: small.fig.orientation
                                        }
                                    }
                                }
                            }
                            ColumnLayout {
                                Layout.alignment: Qt.AlignTop
                                spacing: 4
                                Label {
                                    text: mistake.modelData.given < 0 ? "Skipped" : "You chose"
                                    color: mistake.modelData.given < 0 ? Theme.textMuted : Theme.danger
                                    font.pixelSize: 12
                                }
                                Rectangle {
                                    visible: mistake.modelData.given >= 0
                                    implicitWidth: 52
                                    implicitHeight: 52
                                    radius: 8
                                    color: Theme.surfaceHigh
                                    border.color: Theme.danger
                                    MatrixFigure {
                                        readonly property var fig: mistake.modelData.given >= 0
                                                                   ? mistake.puzzle.choices[mistake.modelData.given] : mistake.puzzle.answer
                                        anchors.fill: parent
                                        anchors.margins: 3
                                        shape: fig.shape
                                        count: fig.count
                                        fill: fig.fill
                                        colourIndex: fig.colour
                                        orientation: fig.orientation
                                    }
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: mistake.modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.orange }] : []
                }
            }
        }
    }
}
