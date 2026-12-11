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
            feedbackFlash.color = verdict === "correct" ? Theme.accent : verdict === "wrong" ? Theme.danger : Theme.textMuted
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
        // 1-5 or A-E pick a choice; Space or Tab skips.
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_5)
            game.choose(event.key - Qt.Key_1)
        else if (event.key >= Qt.Key_A && event.key <= Qt.Key_E)
            game.choose(event.key - Qt.Key_A)
        else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Space)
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
                text: "80 multiple-choice mental-maths questions in 8 minutes, in the style of trading-firm "
                      + "numerical tests. No calculator, no going back. Tap one of the five answers, or skip."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "What comes up"
                Label {
                    Layout.fillWidth: true
                    text: "A fresh random paper every time, ten of each: multiplication, decimal products, "
                          + "division, adding and subtracting decimals, percentages, fractions, multi-step sums "
                          + "and squares."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "The wrong choices are near misses: one off in the last digit, a slipped decimal "
                          + "point, swapped digits or the wrong sign. Work it out rather than guessing."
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

                    Rectangle {
                        id: questionCard
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 64
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border

                        Label {
                            anchors.centerIn: parent
                            width: parent.width - 24
                            horizontalAlignment: Text.AlignHCenter
                            text: game.question
                            font.pixelSize: Math.max(26, Math.min(48, parent.height * 0.4, play.width * 0.09))
                            font.bold: true
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 18
                            color: Theme.text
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
                            PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.35 }
                            PauseAnimation { duration: 120 }
                            NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                        }
                    }
                }

                // Five choices, then Skip.
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                    Layout.preferredHeight: play.wide ? -1 : Math.max(300, Math.min(420, play.height * 0.56))
                    Layout.alignment: Qt.AlignHCenter
                    spacing: play.height < 520 ? 6 : 8

                    Repeater {
                        model: game.choices
                        AbstractButton {
                            id: choice
                            required property string modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: 44
                            onPressed: game.choose(index) // on press: speed matters
                            background: Rectangle {
                                radius: 12
                                color: choice.down ? Theme.border : Theme.surface
                                border.color: Theme.border
                            }
                            contentItem: RowLayout {
                                spacing: 12
                                Rectangle {
                                    Layout.leftMargin: 10
                                    implicitWidth: 30
                                    implicitHeight: 30
                                    radius: 15
                                    color: Theme.tint(Theme.orange, 0.15)
                                    Label {
                                        anchors.centerIn: parent
                                        text: "ABCDE"[choice.index]
                                        color: Theme.orange
                                        font.bold: true
                                        font.pixelSize: 14
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: choice.modelData
                                    font.pixelSize: Math.max(18, Math.min(26, choice.height * 0.42))
                                    font.bold: true
                                    color: Theme.text
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    AccentButton {
                        Layout.fillWidth: true
                        implicitHeight: 44
                        outlined: true
                        font.pixelSize: 15
                        text: "Skip"
                        onClicked: game.skip()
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
