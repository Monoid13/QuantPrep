import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Split Focus"
    background: Rectangle { color: Theme.background }

    readonly property string statsKey: "multitask"
    property bool newBest: false
    // Only full three-minute runs are recorded: the last minute is the hardest, so ending early would
    // otherwise be the easy way to a best score.
    property bool endedEarly: false

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        endedEarly = false
        game.start()
        page.forceActiveFocus()
    }

    // Scores can be negative: shown with a proper minus sign.
    function signed(v) {
        const r = Math.round(v)
        return (r < 0 ? "−" : "") + Math.abs(r)
    }

    MultitaskGame {
        id: game
        onMathAnswered: (correct) => {
            mathFlash.color = correct ? Theme.accent : Theme.danger
            mathFlashAnim.restart()
        }
        onAlertAnswered: (hit) => {
            alertFlash.color = hit ? Theme.accent : Theme.danger
            alertFlashAnim.restart()
        }
        onGameOver: {
            page.endedEarly = elapsedSeconds < durationSeconds - 0.5
            if (page.endedEarly)
                return
            page.newBest = StatsStore.record(page.statsKey, score, {
                mathCorrect: results.mathCorrect, mathWrong: results.mathWrong, mathMissed: results.mathMissed,
                inBandPct: results.inBandPct, alertHits: results.alertHits, alertFalse: results.alertFalse,
                alertMiss: results.alertMiss
            })
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        if (event.key === Qt.Key_Left || event.key === Qt.Key_F)
            game.answer(false)
        else if (event.key === Qt.Key_Right || event.key === Qt.Key_J)
            game.answer(true)
        else if (event.key >= Qt.Key_1 && event.key <= Qt.Key_3)
            game.tapGauge(event.key - Qt.Key_1)
        else if (event.key === Qt.Key_Space)
            game.tapAlert()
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
                text: "Three minutes of doing several things at once, like the multitasking tests some trading "
                      + "firms use. It gets busier every minute."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "The tasks"
                Repeater {
                    model: [
                        "Equations: mark each one TRUE or FALSE. Half are wrong, often only slightly. Each one waits six seconds at most.",
                        "Gauges: each drifts up and down. When one leaves its green band it turns red: tap it to snap it back to the middle. Two gauges at first, three from the second minute.",
                        "Alerts (last minute only): a letter flashes for just over a second. Tap ALERT only when it is your target letter, shown before the game starts; let every other letter pass."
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
                    text: "Equation right +10, wrong −10, too slow −5. Each gauge out of its band costs 5 a second; "
                          + "tapping a gauge that is fine costs 2. Alert caught +10, missed −10, tapped for the wrong "
                          + "letter −10. Scores can go below zero. Only full three-minute runs count towards your stats."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Keys: ← or F false, → or J true, 1–3 tap a gauge, Space for ALERT."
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
                        value: { StatsStore.revision; return page.signed(StatsStore.best(page.statsKey)) }
                    }
                    StatTile {
                        label: "Avg (last 10)"
                        value: { StatsStore.revision; return page.signed(StatsStore.average(page.statsKey, 10)) }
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

        // ---- Play ----
        Item {
            id: play

            ColumnLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
                spacing: 10

                TimerBar {
                    Layout.fillWidth: true
                    timeLeft: game.timeLeft
                    total: game.durationSeconds
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Label {
                        text: "Level " + game.level + " / 3"
                        color: Theme.blue
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Label { text: "Score"; color: Theme.textMuted }
                    Label {
                        text: page.signed(game.score)
                        font.pixelSize: 22
                        font.bold: true
                        color: game.score >= 0 ? Theme.accent : Theme.danger
                    }
                    Button {
                        flat: true
                        text: "End"
                        onClicked: game.stop()
                    }
                }

                // ---- Equation ----
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: equationColumn.implicitHeight + 24
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border

                    ColumnLayout {
                        id: equationColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 12
                        spacing: 8
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: game.equation
                            font.pixelSize: Math.max(24, Math.min(34, play.width * 0.08))
                            font.bold: true
                            color: Theme.text
                        }
                        // Time left on this equation.
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 4
                            radius: 2
                            color: Theme.surfaceHigh
                            Rectangle {
                                width: parent.width * (1 - game.equationAge)
                                height: parent.height
                                radius: 2
                                color: game.equationAge > 0.7 ? Theme.orange : Theme.blue
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            AccentButton {
                                Layout.preferredWidth: 1
                                implicitHeight: 52
                                text: "FALSE"
                                fill: Theme.danger
                                onPressed: game.answer(false)
                            }
                            AccentButton {
                                Layout.preferredWidth: 1
                                implicitHeight: 52
                                text: "TRUE"
                                onPressed: game.answer(true)
                            }
                        }
                    }
                    Rectangle {
                        id: mathFlash
                        anchors.fill: parent
                        radius: parent.radius
                        opacity: 0
                    }
                    SequentialAnimation {
                        id: mathFlashAnim
                        PropertyAction { target: mathFlash; property: "opacity"; value: 0.3 }
                        PauseAnimation { duration: 100 }
                        NumberAnimation { target: mathFlash; property: "opacity"; to: 0; duration: 200 }
                    }
                }

                // ---- Alerts ----
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 64
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: game.alertVisible ? Theme.warning : Theme.border
                    border.width: game.alertVisible ? 2 : 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 10
                        Rectangle {
                            implicitWidth: 48
                            implicitHeight: 48
                            radius: 10
                            color: game.alertVisible ? Theme.tint(Theme.warning, 0.2) : Theme.surfaceHigh
                            Label {
                                anchors.centerIn: parent
                                text: game.alertVisible ? game.alertLetter : ""
                                font.pixelSize: 28
                                font.bold: true
                                color: Theme.warning
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: game.level < 3 ? "Alerts in the last minute. Target letter: " + game.targetLetter
                                                 : "Tap ALERT only for " + game.targetLetter
                            color: game.level < 3 ? Theme.textMuted : Theme.text
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                        AccentButton {
                            Layout.fillWidth: false
                            implicitWidth: 104
                            implicitHeight: 48
                            text: "ALERT"
                            fill: Theme.warning
                            enabled: game.level >= 3
                            onPressed: game.tapAlert()
                        }
                    }
                    Rectangle {
                        id: alertFlash
                        anchors.fill: parent
                        radius: parent.radius
                        opacity: 0
                    }
                    SequentialAnimation {
                        id: alertFlashAnim
                        PropertyAction { target: alertFlash; property: "opacity"; value: 0.3 }
                        PauseAnimation { duration: 100 }
                        NumberAnimation { target: alertFlash; property: "opacity"; to: 0; duration: 200 }
                    }
                }

                // ---- Gauges ----
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 140
                    spacing: 12

                    Repeater {
                        // A count, not the list: the list changes every frame and would rebuild the gauges.
                        model: game.gauges.length
                        Item {
                            id: gauge
                            required property int index
                            readonly property var modelData: game.gauges[index] || { value: 0.5, low: 0.3, high: 0.7, out: false }
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            Rectangle {
                                id: track
                                anchors.top: parent.top
                                anchors.bottom: keyLabel.top
                                anchors.bottomMargin: 6
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: Math.min(parent.width, 110)
                                radius: 12
                                color: gauge.modelData.out ? Theme.tint(Theme.danger, 0.18) : Theme.surface
                                border.color: gauge.modelData.out ? Theme.danger : Theme.border
                                border.width: gauge.modelData.out ? 2 : 1

                                // The green band.
                                Rectangle {
                                    x: 4
                                    width: parent.width - 8
                                    y: (1 - gauge.modelData.high) * parent.height
                                    height: (gauge.modelData.high - gauge.modelData.low) * parent.height
                                    radius: 6
                                    color: Theme.tint(Theme.accent, 0.18)
                                    border.color: Theme.tint(Theme.accent, 0.5)
                                }
                                // The needle.
                                Rectangle {
                                    x: 2
                                    width: parent.width - 4
                                    height: 6
                                    radius: 3
                                    y: Math.max(0, Math.min(parent.height - height, (1 - gauge.modelData.value) * parent.height - height / 2))
                                    color: gauge.modelData.out ? Theme.danger : Theme.text
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onPressed: game.tapGauge(gauge.index)
                                }
                            }
                            Label {
                                id: keyLabel
                                anchors.bottom: parent.bottom
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: gauge.index + 1
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                        }
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Score"
                value: page.signed(game.score)
                valueColor: game.score >= 0 ? Theme.accent : Theme.danger
                highlight: page.newBest
                caption: page.endedEarly ? "Ended early: not recorded"
                         : page.newBest ? "New personal best!"
                         : "Best " + (StatsStore.revision, page.signed(StatsStore.best(page.statsKey)))
            }

            SectionCard {
                title: "Equations"
                RowLayout {
                    spacing: 8
                    StatTile {
                        label: "Right"
                        readonly property int answered: game.results.mathCorrect + game.results.mathWrong
                        value: game.results.mathCorrect + " / " + answered
                        valueColor: Theme.accent
                    }
                    StatTile {
                        label: "Avg answer"
                        value: game.results.mathCorrect + game.results.mathWrong > 0
                               ? game.results.mathSeconds.toFixed(1) + " s" : "—"
                    }
                    StatTile {
                        label: "Too slow"
                        value: game.results.mathMissed
                        valueColor: game.results.mathMissed > 0 ? Theme.orange : Theme.text
                    }
                }
            }

            SectionCard {
                title: "Gauges"
                RowLayout {
                    spacing: 8
                    StatTile {
                        label: "Time in band"
                        value: Math.round(game.results.inBandPct) + "%"
                        valueColor: Theme.accent
                    }
                    StatTile {
                        label: "Avg reaction"
                        value: game.results.gaugeFixes > 0 ? game.results.reactionSeconds.toFixed(1) + " s" : "—"
                    }
                    StatTile {
                        label: "Wasted taps"
                        value: game.results.wastedTaps
                        valueColor: game.results.wastedTaps > 0 ? Theme.orange : Theme.text
                    }
                }
            }

            SectionCard {
                title: "Alerts"
                RowLayout {
                    spacing: 8
                    StatTile { label: "Caught"; value: game.results.alertHits; valueColor: Theme.accent }
                    StatTile {
                        label: "False alarms"
                        value: game.results.alertFalse
                        valueColor: game.results.alertFalse > 0 ? Theme.danger : Theme.text
                    }
                    StatTile {
                        label: "Missed"
                        value: game.results.alertMiss
                        valueColor: game.results.alertMiss > 0 ? Theme.danger : Theme.text
                    }
                }
            }

            SectionCard {
                title: "Every 15 seconds"
                LineChart {
                    Layout.fillWidth: true
                    referenceValue: 0
                    series: [
                        { values: game.buckets.map(b => b.mathPoints), color: Theme.accent },
                        { values: game.buckets.map(b => -b.gaugePenalty), color: Theme.danger }
                    ]
                }
                RowLayout {
                    spacing: 16
                    Label { text: "● Equation points"; color: Theme.accent; font.pixelSize: 12 }
                    Label { text: "● Lost to gauges"; color: Theme.danger; font.pixelSize: 12 }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Watch for the stretch where one line drops: that is where a task slipped as the pace rose."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Tips"
                Label {
                    Layout.fillWidth: true
                    text: "•  Scan in a fixed loop: equation, gauges, alert box, and back.\n"
                          + "•  A red gauge costs 5 points every second, so two seconds in the red undo a right answer: fix gauges first.\n"
                          + "•  Too slow costs 5, while a coin-flip guess averages 0 (+10 or −10): if unsure, guess rather than let it run out.\n"
                          + "•  Don't tap gauges early: a gauge still in its band is a wasted tap.\n"
                          + "•  In the last minute keep the target letter in mind and let every other letter go."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.blue }] }
                }
            }

            AccentButton {
                text: "Play again"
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
