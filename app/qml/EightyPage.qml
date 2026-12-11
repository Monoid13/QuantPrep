import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "80 in 8"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: game.negativeMarking ? "eighty" : "eighty-nopenalty"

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

    EightyGame {
        id: game
        onAnswered: (verdict) => {
            feedback.color = Theme.tint(verdict === "correct" ? Theme.accent
                                       : verdict === "wrong" ? Theme.danger : Theme.textMuted, 0.4)
            flash.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            correct: correct, wrong: wrong, skipped: skipped, seconds: elapsedSeconds
        })
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        const t = event.text
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9) {
            game.pressKey(String(event.key - Qt.Key_0))
        } else if (t === "." || t === ",") {
            game.pressKey(".")
        } else if (t === "-") {
            game.pressKey("-")
        } else if (event.key === Qt.Key_Backspace) {
            game.pressKey("back")
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            game.submit()
        } else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Space) {
            game.skip()
        } else if (event.key === Qt.Key_Escape) {
            game.stop()
        } else {
            return
        }
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: game.running ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "80 mental-maths questions in 8 minutes, in the style of trading-firm numerical tests. "
                      + "No calculator, no going back. Type each answer and press OK, or skip it."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "What comes up"
                Label {
                    Layout.fillWidth: true
                    text: "A fresh random paper every time, ten of each: two-digit multiplication, decimal "
                          + "products, division with decimals, adding and subtracting decimals, percentages, "
                          + "fractions, multi-step sums (some negative) and squares."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Answers are exact: type 0.375, not .38. Use − for negative answers."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Scoring"
                Switch {
                    Layout.fillWidth: true
                    text: "Negative marking (wrong answer −1)"
                    checked: game.negativeMarking
                    onToggled: game.negativeMarking = checked
                }
                Label {
                    Layout.fillWidth: true
                    text: game.negativeMarking
                          ? "Correct +1, wrong −1, skipped 0. Guessing costs you: skip what you can't do quickly."
                          : "Correct +1, wrong and skipped 0."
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
                        value: { StatsStore.revision; return StatsStore.best(page.statsKey).toFixed(0) }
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
                rowSpacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 12

                    TimerBar {
                        Layout.fillWidth: true
                        timeLeft: game.timeLeft
                        total: game.durationSeconds
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14
                        Label {
                            text: "Q " + Math.min(game.index + 1, game.total) + " / " + game.total
                            color: Theme.textMuted
                        }
                        Item { Layout.fillWidth: true }
                        Label { text: "✓ " + game.correct; color: Theme.accent; font.bold: true }
                        Label { text: "✕ " + game.wrong; color: Theme.danger; font.bold: true }
                        Label { text: "» " + game.skipped; color: Theme.textMuted; font.bold: true }
                        Button {
                            flat: true
                            text: "End"
                            onClicked: game.stop()
                        }
                    }

                    // Pace: where you are against the 6-second-a-question schedule.
                    Label {
                        Layout.fillWidth: true
                        readonly property real target: game.elapsedSeconds / (game.durationSeconds / game.total)
                        readonly property int ahead: game.index - Math.floor(target)
                        text: ahead >= 0 ? "On pace (+" + ahead + ")" : "Behind pace by " + (-ahead)
                        color: ahead >= 0 ? Theme.textMuted : Theme.orange
                        font.pixelSize: 12
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 48

                        Label {
                            id: questionLabel
                            anchors.centerIn: parent
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: game.question
                            font.pixelSize: Math.max(28, Math.min(52, parent.height * 0.4, play.width * 0.09))
                            font.bold: true
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 18
                            color: Theme.text
                        }
                    }

                    Rectangle {
                        id: feedback
                        Layout.fillWidth: true
                        implicitHeight: Math.max(48, Math.min(64, play.height * 0.09))
                        radius: 12
                        color: Theme.surface
                        border.color: Theme.accent
                        border.width: 2
                        Label {
                            anchors.centerIn: parent
                            text: game.input === "" ? "Answer" : game.input
                            color: game.input === "" ? Theme.textMuted : Theme.text
                            font.pixelSize: Math.min(30, parent.height * 0.5)
                            font.bold: game.input !== ""
                        }
                        SequentialAnimation {
                            id: flash
                            PauseAnimation { duration: 140 }
                            ColorAnimation { target: feedback; property: "color"; to: Theme.surface; duration: 220 }
                        }
                    }
                }

                GridLayout {
                    id: pad
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                    Layout.preferredHeight: play.wide ? -1 : Math.max(220, Math.min(340, play.height * 0.45))
                    Layout.alignment: Qt.AlignHCenter
                    columns: 4
                    rowSpacing: play.height < 420 ? 6 : 8
                    columnSpacing: rowSpacing

                    Repeater {
                        // Phone layout, with the editing keys down the right.
                        model: ["1", "2", "3", "back", "4", "5", "6", "-", "7", "8", "9", ".",
                                "skip", "0", "clear", "ok"]
                        KeypadButton {
                            required property string modelData
                            readonly property var labels: ({ back: "⌫", "-": "−", skip: "Skip", clear: "C", ok: "OK" })
                            label: labels[modelData] !== undefined ? labels[modelData] : modelData
                            emphasised: !/^[0-9]$/.test(modelData) && modelData !== "ok"
                            primary: modelData === "ok"
                            onTapped: {
                                if (modelData === "ok")
                                    game.submit()
                                else if (modelData === "skip")
                                    game.skip()
                                else
                                    game.pressKey(modelData)
                            }
                        }
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: game.negativeMarking ? "Score (negative marking)" : "Score"
                value: game.score
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "Best " + (StatsStore.revision, StatsStore.best(page.statsKey).toFixed(0))
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Correct"; value: game.correct; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: game.skipped }
            }
            RowLayout {
                spacing: 10
                StatTile {
                    label: "Accuracy"
                    value: game.correct + game.wrong > 0
                           ? Math.round(100 * game.correct / (game.correct + game.wrong)) + "%" : "—"
                }
                StatTile {
                    label: "Reached"
                    value: game.index + " / " + game.total
                }
                StatTile {
                    label: "Sec / question"
                    value: game.index > 0 ? (game.elapsedSeconds / game.index).toFixed(1) : "—"
                }
            }

            SectionCard {
                title: "By topic"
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
                title: "Wrong and skipped"
                visible: game.mistakes.length > 0
                Repeater {
                    model: game.mistakes
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            text: modelData.text + " = " + modelData.answer
                            elide: Text.ElideRight
                        }
                        Label {
                            text: modelData.given === "" ? "skipped" : modelData.given
                            color: modelData.given === "" ? Theme.textMuted : Theme.danger
                            font.bold: modelData.given !== ""
                            font.strikeout: modelData.given !== ""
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
                text: "Try another paper"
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
