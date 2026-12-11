import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Order Book"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property string statsKey: "orderbook"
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

    OrderBookGame {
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
                text: "20 questions in 10 minutes on reading an order book, the way a trader sees it: a depth "
                      + "ladder of bids and asks, the orders that arrive and the trades they print. They start with "
                      + "the spread and the mid and get harder: sweeps, microprice and queue position, then order "
                      + "sequences, slippage and the tape. Tap one of the five answers, or skip. No going back."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "How the book works"
                Repeater {
                    model: [
                        "Prices are in dollars with a tick of $0.01. Sizes are in lots of 100 to 1,500; a fill of 300 lots at 25.42 costs 300 × $25.42.",
                        "Asks (offers to sell) are above, bids (offers to buy) below. The best bid is the highest bid, the best ask the lowest ask; spread = best ask − best bid.",
                        "Price-time priority: better prices trade first, and at one price the orders that came first trade first.",
                        "A market order takes liquidity from the best price outward until it is filled.",
                        "A limit order priced at or through the other side's best is marketable: it trades first, and the rest rests at its limit.",
                        "Mid = (best bid + best ask) / 2. Microprice = (bid × ask size + ask × bid size) / (bid size + ask size), using the top-of-book sizes: it leans toward the side with less size.",
                        "Top-of-book imbalance = bid size / (bid size + ask size).",
                        "On the tape, B is a buyer-initiated trade (it lifted the ask) and S a seller-initiated one (it hit the bid)."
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
            readonly property bool compact: height < 700
            readonly property string shownQuestion: page.reviewing ? game.lastQuestion : game.question
            readonly property var shownChoices: page.reviewing ? game.lastChoices : game.choices
            readonly property var snapshot: game.snapshot(page.reviewing ? game.index - 1 : game.index)

            GridLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                columns: play.wide ? 2 : 1
                columnSpacing: 24
                rowSpacing: play.compact ? 8 : 12

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: play.compact ? 6 : 10

                    // Progress, clock and score on one line, with a thin bar for the time left.
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: "Q " + Math.min(game.index + (page.reviewing ? 0 : 1), game.total) + " / " + game.total
                            color: Theme.textMuted
                        }
                        Label {
                            text: Theme.clock(game.timeLeft)
                            color: game.timeLeft <= 30 ? Theme.danger : Theme.text
                            font.bold: true
                        }
                        Item { Layout.fillWidth: true }
                        Label { text: "✓ " + game.correct; color: Theme.accent; font.bold: true }
                        Label { text: "✕ " + game.wrong; color: Theme.danger; font.bold: true }
                        Label { text: "» " + game.skipped; color: Theme.textMuted; font.bold: true }
                        Button {
                            flat: true
                            text: "End"
                            implicitHeight: 36
                            topInset: 0
                            bottomInset: 0
                            onClicked: game.stop()
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 4
                        radius: 2
                        color: Theme.surfaceHigh
                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, game.timeLeft / Math.max(1, game.durationSeconds)))
                            height: parent.height
                            radius: 2
                            color: game.timeLeft <= 30 ? Theme.danger : Theme.accent
                        }
                    }

                    BookLadder {
                        Layout.fillWidth: true
                        snapshot: play.snapshot
                        // Questions only need three levels a side; short screens (phones held either way) show just those.
                        levels: play.height < 600 ? 3 : 4
                        rowHeight: play.height < 450 ? 17 : play.compact ? 20 : 24
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 60
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4
                            Label {
                                Layout.fillWidth: true
                                text: page.reviewing ? "Not quite: the right answer is in green" : game.category
                                color: page.reviewing ? Theme.danger : Theme.warning
                                font.pixelSize: 11
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                text: play.shownQuestion
                                wrapMode: Text.WordWrap
                                font.pixelSize: Math.max(14, Math.min(18, play.width * 0.044))
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 11
                                color: Theme.text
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
                }

                // Five choices and Skip: two to a row on phones, one column beside the book on wide screens.
                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : Theme.maxContentWidth
                    Layout.preferredHeight: play.wide ? -1 : Math.max(150, Math.min(220, play.height * 0.27))
                    Layout.alignment: Qt.AlignHCenter
                    columns: play.wide ? 1 : 2
                    rowSpacing: play.compact ? 6 : 8
                    columnSpacing: 8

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
                            Layout.preferredWidth: 1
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
                                spacing: 8
                                Rectangle {
                                    Layout.leftMargin: 8
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    radius: 13
                                    color: Theme.tint(Theme.warning, 0.15)
                                    Label {
                                        anchors.centerIn: parent
                                        text: "ABCDE"[choice.index]
                                        color: Theme.warning
                                        font.bold: true
                                        font.pixelSize: 13
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.rightMargin: 6
                                    verticalAlignment: Text.AlignVCenter
                                    text: choice.modelData
                                    font.pixelSize: Math.max(15, Math.min(20, choice.height * 0.36))
                                    font.bold: true
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 11
                                    color: choice.isAnswer ? Theme.accent : choice.isGiven ? Theme.danger : Theme.text
                                }
                            }
                        }
                    }

                    AccentButton {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        Layout.minimumHeight: 44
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
                StatTile { label: "Time"; value: Theme.clock(game.elapsedSeconds) }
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
                            text: modelData.book
                            color: Theme.textMuted
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: modelData.events !== ""
                            text: modelData.events
                            color: Theme.warning
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: modelData.tape !== ""
                            text: "Tape: " + modelData.tape
                            color: Theme.textMuted
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.given === "" ? "Skipped" : "You: " + modelData.given
                            color: modelData.given === "" ? Theme.textMuted : Theme.danger
                            wrapMode: Text.WordWrap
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
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.orange }] }
                }
            }

            AccentButton {
                text: "New paper"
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
