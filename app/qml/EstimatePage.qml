import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Quick Estimates: three minutes of rough mental maths, typed on a keypad.
Page {
    id: page
    title: "Quick Estimates"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: "estimates"
    readonly property bool inGame: game.running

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

    function points(v) {
        return Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
    }

    function gradeColor(grade) {
        return grade === "right" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    // "+12%" or "−3.4%": the signed error of an estimate.
    function errorText(e) {
        const a = Math.abs(e)
        const s = a >= 10 ? a.toFixed(0) : a.toFixed(1)
        return (s === "0.0" ? "" : e > 0 ? "+" : "−") + s + "%"
    }

    EstimationGame {
        id: game
        onAnswered: (grade) => {
            feedbackFlash.color = page.gradeColor(grade)
            flash.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            right: right, close: close, wrong: wrong, skipped: skipped, answered: attempts,
            avgError: avgError, seconds: elapsedSeconds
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
        else if (t === "-" || t === "−")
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
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "estimates"
                statsKey: page.statsKey
                format: v => Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
                description: "Three minutes of rough maths: products, quotients, percentages, square roots and "
                             + "compound growth. Nobody wants the exact answer, just a good one, fast."
            }

            SectionCard {
                title: "Rules"
                Repeater {
                    model: [
                        "Type an estimate and press OK. Within 5% of the exact answer scores a point; within 15% scores half.",
                        "Every answer moves on to a new problem. Skip if one looks slow: there is no penalty.",
                        "Three levels: quick products, quotients and percentages first, then long division, roots and ratios, then dividing by decimals, chains and growth.",
                        "Ratio questions are answered in percent: type 37 for 37%."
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
                title: "Shortcuts"
                Repeater {
                    model: [
                        "Round one factor, then correct: 47 × 389 ≈ 50 × 389 − 3 × 389.",
                        "17% = 10% + 5% + 2%.",
                        "Dividing by 0.37 is multiplying by about 2.7.",
                        "Bracket square roots: 76² = 5,776, so √5,830 is a little over 76.",
                        "Rule of 72: at r% money doubles in about 72/r years."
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

                    PlayHeader {
                        progressText: "#" + (game.attempts + 1)
                        timeLeft: game.timeLeft
                        timeTotal: game.durationSeconds
                        scoreText: page.points(game.score)
                        onEndClicked: game.stop()
                        Label { text: "✓ " + game.right; color: Theme.accent; font.bold: true }
                        Label { text: "~ " + game.close; color: Theme.warning; font.bold: true }
                        Label { text: "✕ " + game.wrong; color: Theme.danger; font.bold: true }
                    }

                    // The previous answer against the exact one.
                    Label {
                        Layout.fillWidth: true
                        visible: game.last.text !== undefined
                        text: game.last.text === undefined ? ""
                              : game.last.grade === "skipped" ? "Skipped  ·  " + game.last.text + " ≈ " + game.last.answer
                              : "≈ " + game.last.answer + "  ·  you " + game.last.given + " (" + page.errorText(game.last.error) + ")"
                        color: page.gradeColor(game.last.grade)
                        font.pixelSize: 13
                        font.bold: game.last.grade !== "skipped"
                        elide: Text.ElideRight
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 80

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: parent.width
                            spacing: 6
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: game.kindName.toUpperCase()
                                color: Theme.warning
                                font.pixelSize: 12
                                font.bold: true
                                font.letterSpacing: 1
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: game.problem
                                wrapMode: Text.WordWrap
                                font.pixelSize: game.problem.length > 18 ? Math.max(20, Math.min(28, play.width * 0.055))
                                                                         : Math.max(26, Math.min(40, play.width * 0.08))
                                font.bold: true
                                color: Theme.text
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: Math.max(48, Math.min(60, play.height * 0.085))
                        radius: 12
                        color: Theme.surface
                        border.color: Theme.accent
                        border.width: 2
                        Label {
                            anchors.centerIn: parent
                            text: game.input === "" ? (game.percent ? "Estimate in %" : "Estimate")
                                                    : game.input + (game.percent ? " %" : "")
                            color: game.input === "" ? Theme.textMuted : Theme.text
                            font.pixelSize: Math.min(28, parent.height * 0.5)
                            font.bold: game.input !== ""
                        }
                        // A tinted overlay flashes the grade of the last answer.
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
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: game.reset()

            ResultHeader {
                label: "Points"
                value: game.score.toFixed(1)
                highlight: page.newBest
                caption: StatsStore.revision >= 0 ? "Best " + page.points(StatsStore.best(page.statsKey)) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: game.right; valueColor: Theme.accent }
                StatTile { label: "Close"; value: game.close; valueColor: Theme.warning }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
            }
            RowLayout {
                spacing: 10
                StatTile { label: "Skipped"; value: game.skipped }
                StatTile { label: "Answered"; value: game.attempts - game.skipped }
                StatTile {
                    label: "Avg error"
                    value: game.attempts > game.skipped ? (game.avgError >= 10 ? game.avgError.toFixed(0) : game.avgError.toFixed(1)) + "%" : "—"
                }
            }

            SectionCard {
                title: "By type"
                visible: game.breakdown.length > 0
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
                            text: modelData.close > 0 ? modelData.close + " close" : ""
                            color: Theme.warning
                            font.pixelSize: 12
                        }
                        Label {
                            text: modelData.wrong > 0 ? modelData.wrong + " wrong" : ""
                            color: Theme.danger
                            font.pixelSize: 12
                        }
                        Label {
                            Layout.preferredWidth: 52
                            horizontalAlignment: Text.AlignRight
                            text: modelData.right + " / " + modelData.total
                            font.bold: true
                            color: modelData.right === modelData.total ? Theme.accent : Theme.text
                        }
                    }
                }
            }

            SectionCard {
                title: "Review"
                visible: game.review.length > 0
                spacing: 14
                Repeater {
                    model: game.review
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: modelData.kind
                            color: Theme.warning
                            font.pixelSize: 11
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.grade === "skipped" ? "Skipped"
                                  : "You: " + modelData.given + " (" + page.errorText(modelData.error) + ")"
                            color: page.gradeColor(modelData.grade)
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "Answer: " + modelData.answer + " (5% band " + modelData.band + ")"
                            color: Theme.accent
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.tip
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
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.warning }] : []
                }
            }
        }
    }
}
