import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Number sequences or the probability / EV drill: a timed set of typed answers.
Page {
    id: page
    property string kind: "sequences"
    readonly property bool probability: kind === "probability"
    title: probability ? "Probability & EV" : "Number Sequences"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: kind

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        game.start()
        page.forceActiveFocus()
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    QuizGame {
        id: game
        kind: page.kind
        onAnswered: (grade) => {
            feedbackFlash.color = page.gradeColor(grade)
            flash.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            correct: correct, close: close, wrong: wrong, skipped: skipped, seconds: elapsedSeconds
        })
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        const t = event.text
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            game.pressKey(String(event.key - Qt.Key_0))
        else if (t === "." || t === ",")
            game.pressKey(".")
        else if (t === "-" || t === "\u2212")
            game.pressKey("-")
        else if (event.key === Qt.Key_Backspace)
            game.pressKey("back")
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            game.submit()
        else if (event.key === Qt.Key_Tab)
            game.skip()
        else if (event.key === Qt.Key_Escape)
            game.stop()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: game.running ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: page.probability
                      ? "12 probability and expected-value questions in 8 minutes. Half are Exact: the answer "
                        + "is clean, so give it to one decimal place. Half are Estimates: get close, no need to "
                        + "be precise. Full marks score 2, nearly right scores 1."
                      : "20 number sequences in 10 minutes. Find the next term. Rules range from second "
                        + "differences to interleaved sequences, recurrences and alternating operations."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: page.probability ? "What comes up" : "Tips"
                Label {
                    Layout.fillWidth: true
                    text: page.probability
                          ? "Exact: dice totals, coin-pattern waiting times, reroll games, Kelly betting, fair "
                            + "gambler's ruin, Bayes with counts, two-card draws, variance of dice sums.\n"
                            + "Estimate: at least one six, birthdays, 100 coin flips, coupon collector, Bayes with "
                            + "rates, aces in a hand, biased gambler's ruin, expected maximum.\n"
                            + "Each question says which kind it is. Percentage answers are typed as a number "
                            + "(37.5 for 37.5%)."
                          : "Look at the differences first, then the differences of those. If they jump about, "
                            + "try odd and even places separately, or a rule using the previous two terms."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                RowLayout {
                    spacing: 8
                    visible: { StatsStore.revision; return StatsStore.hasScores(page.statsKey) }
                    StatTile {
                        label: "Best"
                        valueColor: Theme.accent
                        value: { StatsStore.revision; return StatsStore.best(page.statsKey).toFixed(0) + " / " + game.maxScore }
                    }
                    StatTile {
                        label: "Avg (last 10)"
                        value: { StatsStore.revision; return StatsStore.average(page.statsKey, 10).toFixed(1) }
                    }
                    StatTile {
                        label: "Played"
                        value: { StatsStore.revision; return StatsStore.plays(page.statsKey) }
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
            readonly property bool wide: width > height * 1.2

            GridLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                columns: play.wide ? 2 : 1
                columnSpacing: 24
                rowSpacing: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10

                    TimerBar {
                        Layout.fillWidth: true
                        timeLeft: game.timeLeft
                        total: game.durationSeconds
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: "Q " + Math.min(game.index + 1, game.total) + " / " + game.total
                                  + (game.topic !== "" ? "  ·  " + game.topic : "")
                            color: Theme.textMuted
                        }
                        Item { Layout.fillWidth: true }
                        Label { text: "Score " + game.score; color: Theme.accent; font.bold: true }
                        Button {
                            flat: true
                            text: "End"
                            onClicked: game.stop()
                        }
                    }

                    // The previous answer, so mistakes are seen straight away.
                    Label {
                        Layout.fillWidth: true
                        visible: game.last.text !== undefined
                        text: game.last.text === undefined ? ""
                              : (game.last.grade === "skipped" ? "Skipped" : game.last.grade === "correct" ? "✓" : game.last.grade === "close" ? "≈ Close" : "✕")
                                + "  ·  answer " + game.last.answer
                        color: page.gradeColor(game.last.grade)
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 60

                        Label {
                            anchors.centerIn: parent
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: game.question
                            wrapMode: Text.WordWrap
                            font.pixelSize: page.probability ? Math.max(15, Math.min(20, play.width * 0.045))
                                                             : Math.max(20, Math.min(34, play.width * 0.065))
                            font.bold: !page.probability
                            fontSizeMode: Text.Fit
                            height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            minimumPixelSize: 13
                            color: Theme.text
                        }
                    }

                    Rectangle {
                        id: feedback
                        Layout.fillWidth: true
                        implicitHeight: Math.max(48, Math.min(60, play.height * 0.085))
                        radius: 12
                        color: Theme.surface
                        border.color: Theme.accent
                        border.width: 2
                        Label {
                            anchors.centerIn: parent
                            text: game.input === "" ? (game.percent ? "Answer in %" : "Answer")
                                                    : game.input + (game.percent ? " %" : "")
                            color: game.input === "" ? Theme.textMuted : Theme.text
                            font.pixelSize: Math.min(28, parent.height * 0.5)
                            font.bold: game.input !== ""
                        }
                        // A tinted overlay flashes the verdict, so the box keeps its own colour binding.
                        Rectangle {
                            id: feedbackFlash
                            anchors.fill: parent
                            radius: parent.radius
                            opacity: 0
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.4 }
                            PauseAnimation { duration: 140 }
                            NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                        }
                    }
                }

                AnswerKeypad {
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                    Layout.preferredHeight: play.wide ? -1 : Math.max(210, Math.min(320, play.height * 0.42))
                    Layout.alignment: Qt.AlignHCenter
                    rowSpacing: play.height < 420 ? 6 : 8
                    columnSpacing: rowSpacing
                    onKeyTapped: (key) => game.pressKey(key)
                    onSubmitted: game.submit()
                    onSkipped: game.skip()
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Score out of " + game.maxScore
                value: game.score
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "Best " + (StatsStore.revision, StatsStore.best(page.statsKey).toFixed(0))
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Correct"; value: game.correct; valueColor: Theme.accent }
                StatTile { visible: page.probability; label: "Close"; value: game.close; valueColor: Theme.warning }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: game.skipped }
            }

            SectionCard {
                title: "Review"
                spacing: 12
                Repeater {
                    model: game.review
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: (index + 1) + ".  " + modelData.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: "Answer " + modelData.answer
                                color: Theme.accent
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: modelData.grade === "skipped" ? "skipped"
                                      : (modelData.grade === "close" ? "close: " : modelData.grade === "wrong" ? "you: " : "✓ ") + modelData.given
                                color: page.gradeColor(modelData.grade)
                                font.bold: modelData.grade !== "skipped"
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.explanation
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
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.accent }] }
                }
            }

            AccentButton {
                text: "Another set"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Back to set-up"
                onClicked: game.reset()
            }
        }
    }
}
