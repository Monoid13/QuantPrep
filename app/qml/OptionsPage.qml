import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Options Basics"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: "options"
    // After a wrong answer the question stays up with the right answer in green, and input is locked briefly.
    readonly property bool reviewing: cooldown.running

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

    OptionsGame {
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
        interval: 800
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
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "20 multiple-choice options questions in 10 minutes, the kind asked in trading interviews. "
                      + "They start with payoffs and get harder: parity, spreads and straddles, then delta and the "
                      + "Greeks. Tap one of the five answers, or skip. No going back."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Key facts"
                Repeater {
                    model: [
                        "Each option is on one share. No interest unless a question says so.",
                        "Payoff at expiry: a call pays max(S − K, 0), a put max(K − S, 0). Profit takes off the premium paid.",
                        "Put-call parity: C − P = S − K. With interest, use today's value of the strike: C − P = S − PV(K).",
                        "Spreads: the most a spread pays is the gap between its strikes. A bought straddle breaks even at the strike ± the total premium.",
                        "Straddle rule of thumb: an at-the-money straddle costs about 0.8 × σ × S × √T (√T is 0.5 for three months, about 0.29 for a month, 0.139 for a week).",
                        "Delta: about 0.5 at the money, near 1 deep in the money. Call delta − put delta = 1. Delta is roughly the chance of ending in the money.",
                        "Owning options: gamma +, vega +, theta −. Selling them flips every sign."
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
                    text: "One point per right answer; no penalty for wrong ones. After a mistake the right answer "
                          + "shows in green for a moment, and the results go through each one with the working."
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
                        value: { StatsStore.revision; return StatsStore.best(page.statsKey).toFixed(0) + " / " + game.total }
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
            readonly property string shownQuestion: page.reviewing ? game.lastQuestion : game.question
            readonly property var shownChoices: page.reviewing ? game.lastChoices : game.choices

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
                    spacing: 10

                    TimerBar {
                        Layout.fillWidth: true
                        timeLeft: game.timeLeft
                        total: game.durationSeconds
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14
                        Label {
                            text: "Q " + Math.min(game.index + (page.reviewing ? 0 : 1), game.total) + " / " + game.total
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

                    Label {
                        Layout.fillWidth: true
                        text: page.reviewing ? "Not quite: the right answer is in green" : game.category
                        color: page.reviewing ? Theme.danger : Theme.warning
                        font.pixelSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 90
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border

                        Label {
                            anchors.fill: parent
                            anchors.margins: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            text: play.shownQuestion
                            wrapMode: Text.WordWrap
                            font.pixelSize: Math.max(15, Math.min(20, play.width * 0.048))
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 12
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
                            PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.3 }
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
                    Layout.preferredHeight: play.wide ? -1 : Math.max(300, Math.min(400, play.height * 0.55))
                    Layout.alignment: Qt.AlignHCenter
                    spacing: play.height < 520 ? 6 : 8

                    Repeater {
                        model: play.shownChoices
                        AbstractButton {
                            id: choice
                            required property string modelData
                            required property int index
                            readonly property bool isAnswer: page.reviewing && index === game.lastCorrectIndex
                            readonly property bool isGiven: page.reviewing && index === game.lastGivenIndex
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: 44
                            onPressed: page.choose(index) // on press: speed matters
                            background: Rectangle {
                                radius: 12
                                color: choice.isAnswer ? Theme.tint(Theme.accent, 0.25)
                                       : choice.isGiven ? Theme.tint(Theme.danger, 0.2)
                                       : choice.down ? Theme.border : Theme.surface
                                border.color: choice.isAnswer ? Theme.accent : choice.isGiven ? Theme.danger : Theme.border
                                border.width: choice.isAnswer || choice.isGiven ? 2 : 1
                            }
                            contentItem: RowLayout {
                                spacing: 12
                                Rectangle {
                                    Layout.leftMargin: 10
                                    implicitWidth: 30
                                    implicitHeight: 30
                                    radius: 15
                                    color: Theme.tint(Theme.warning, 0.15)
                                    Label {
                                        anchors.centerIn: parent
                                        text: "ABCDE"[choice.index]
                                        color: Theme.warning
                                        font.bold: true
                                        font.pixelSize: 14
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.rightMargin: 8
                                    verticalAlignment: Text.AlignVCenter
                                    text: choice.modelData
                                    // Numbers big, sentences smaller and wrapped.
                                    font.pixelSize: choice.modelData.length > 12 ? 15 : Math.max(18, Math.min(24, choice.height * 0.4))
                                    font.bold: true
                                    wrapMode: Text.WordWrap
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 11
                                    color: choice.isAnswer ? Theme.accent : choice.isGiven ? Theme.danger : Theme.text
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
                        enabled: !page.reviewing
                        onClicked: page.skip()
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Score out of " + game.total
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
                    value: game.index > 0 ? (game.elapsedSeconds / game.index).toFixed(0) : "—"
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
                title: "Review"
                visible: game.mistakes.length > 0
                spacing: 14
                Repeater {
                    model: game.mistakes
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: modelData.category
                            color: Theme.warning
                            font.pixelSize: 11
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "Answer: " + modelData.answer
                            color: Theme.accent
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.given === "" ? "Skipped" : "You: " + modelData.given
                            color: modelData.given === "" ? Theme.textMuted : Theme.danger
                            wrapMode: Text.WordWrap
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
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.warning }] }
                }
            }

            AccentButton {
                text: "Try another set"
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
