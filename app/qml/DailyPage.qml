import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Daily Workout: the same 30 questions for everyone on a given date, untimed, with a streak.
Page {
    id: page
    title: "Daily Workout"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    property bool recorded: false
    readonly property bool inGame: workout.running
    readonly property var daily: StatsStore.revision >= 0 ? StatsStore.dailySummary(StatsStore.today) : ({})

    function handleBack() {
        if (workout.running) {
            play.revealing = false
            workout.reset()
            return true
        }
        return false
    }

    function startDaily() {
        newBest = false
        recorded = false
        play.revealing = false
        workout.startDaily()
        page.forceActiveFocus()
    }

    function startPractice() {
        newBest = false
        recorded = false
        play.revealing = false
        workout.startPractice()
        page.forceActiveFocus()
    }

    function formatScore(v) {
        return Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
    }

    // "2026-12-11" -> "Friday 11 December"
    function longDate(iso) {
        const parts = iso.split("-")
        if (parts.length !== 3)
            return iso
        const d = new Date(Number(parts[0]), Number(parts[1]) - 1, Number(parts[2]))
        return ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"][d.getDay()] + " "
               + d.getDate() + " "
               + ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October",
                  "November", "December"][d.getMonth()]
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    DailyWorkout {
        id: workout
        onGameOver: {
            // Only the first finish of the day's own workout counts; replays and practice are not recorded.
            if (workout.mode === "daily" && !StatsStore.hasDaily(workout.date)) {
                page.recorded = true
                page.newBest = StatsStore.record("daily", workout.score, {
                    date: workout.date, correct: workout.correct, close: workout.close, wrong: workout.wrong,
                    skipped: workout.skipped, seconds: workout.elapsedSeconds, sections: workout.sectionScores()
                })
            }
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (play.handleKey(event))
            event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: workout.running || (workout.finished && play.revealing) ? 1 : workout.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            // Short labels: both have to fit side by side on a 360 px phone. A replay is marked as not scored
            // on its results.
            primaryText: page.daily.doneToday ? "Replay" : "Start workout"
            secondaryText: "Practice workout"
            onPrimaryClicked: page.startDaily()
            onSecondaryClicked: page.startPractice()

            GameHeader {
                gameKey: "daily"
                headline: page.longDate(StatsStore.today)
                description: "The same 30 questions for everyone today; a new workout at midnight."
            }

            RowLayout {
                spacing: 8
                StatTile {
                    label: "Current streak"
                    value: page.daily.streak + (page.daily.streak === 1 ? " day" : " days")
                    valueColor: Theme.accent
                }
                StatTile { label: "Best streak"; value: page.daily.bestStreak }
                StatTile { label: "Days done"; value: page.daily.days }
            }

            // The last seven days, today on the right.
            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: page.daily.week
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 4
                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: 30
                            implicitHeight: 30
                            radius: 15
                            color: modelData.done ? Theme.accent : "transparent"
                            border.width: modelData.today ? 2 : 1
                            border.color: modelData.today ? Theme.accent : Theme.border
                            Label {
                                anchors.centerIn: parent
                                visible: modelData.done
                                text: "✓"
                                color: Theme.accentText
                                font.bold: true
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: modelData.label
                            color: modelData.today ? Theme.text : Theme.textMuted
                            font.pixelSize: 12
                            font.bold: modelData.today
                        }
                    }
                }
            }

            SectionCard {
                title: "Today's 30 questions"
                Label {
                    Layout.fillWidth: true
                    text: workout.sections.map(s => s.name + " ×" + s.count).join("  ·  ")
                    color: Theme.text
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "No clock: take your time. A right answer scores 1, a close estimate ½. Wrong answers "
                          + "show the working and go to Review Mistakes."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            Label {
                Layout.fillWidth: true
                visible: !page.daily.doneToday && page.daily.streak > 0
                horizontalAlignment: Text.AlignHCenter
                text: "Do today's workout to keep your " + page.daily.streak + "-day streak"
                color: Theme.warning
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Rectangle {
                Layout.fillWidth: true
                visible: page.daily.doneToday
                implicitHeight: 52
                radius: 12
                color: Theme.tint(Theme.accent, 0.15)
                border.color: Theme.accent
                Label {
                    anchors.centerIn: parent
                    text: "✓ Done today: " + page.formatScore(page.daily.todayScore) + " / 30"
                    color: Theme.accent
                    font.pixelSize: 16
                    font.bold: true
                }
            }
            Label {
                Layout.fillWidth: true
                visible: page.daily.doneToday
                horizontalAlignment: Text.AlignHCenter
                text: "Replays aren't scored. Come back tomorrow for a new workout."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }

        // ---- Playing ----
        DrillPlay {
            id: play
            runner: workout
            heading: "Q " + Math.min(workout.index + (revealing ? 0 : 1), workout.total) + "/" + workout.total + "  ·  "
                     + (revealing ? (shown.section || "")
                                  : workout.total > 0 ? workout.sections[workout.sectionIndex].name + " "
                                                        + workout.sectionPosition.replace(/ /g, "") : "")
            scoreText: "Score " + page.formatScore(workout.score)
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Practice workout"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.startPractice()
            onSecondaryClicked: workout.reset()

            ResultHeader {
                label: workout.mode === "practice" ? "Practice workout" : "Daily workout · " + page.longDate(workout.date)
                value: page.formatScore(workout.score) + " / " + workout.total
                highlight: page.recorded && page.newBest && StatsStore.plays("daily") > 1
                badge: highlight ? "★ New best" : ""
                caption: workout.mode === "practice" ? "Practice: not scored"
                         : !page.recorded ? "Replay: not scored"
                         : "Day streak: " + page.daily.streak
            }

            RowLayout {
                spacing: 8
                StatTile { label: "Correct"; value: workout.correct; valueColor: Theme.accent }
                StatTile { label: "Close"; value: workout.close; valueColor: Theme.warning }
                StatTile { label: "Wrong"; value: workout.wrong; valueColor: Theme.danger }
                StatTile { label: "Time"; value: Theme.clock(workout.elapsedSeconds) }
            }

            SectionCard {
                title: "By section"
                spacing: 8
                Repeater {
                    model: workout.breakdown
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                            Label {
                                text: page.formatScore(modelData.points) + " / " + modelData.max
                                font.bold: true
                                color: modelData.points === modelData.max ? Theme.accent : Theme.text
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 4
                            radius: 2
                            color: Theme.surfaceHigh
                            Rectangle {
                                width: parent.width * (modelData.max > 0 ? modelData.points / modelData.max : 0)
                                height: parent.height
                                radius: 2
                                color: Theme.accent
                            }
                        }
                    }
                }
            }

            AccentButton {
                readonly property int saved: MistakeDeck.collecting ? workout.wrong : 0
                visible: saved > 0
                text: saved + (saved === 1 ? " mistake saved" : " mistakes saved") + ": Review later"
                variant: "tonal"
                fill: Theme.warning
                font.pixelSize: 15
                onClicked: page.StackView.view.push(Qt.resolvedUrl("ReviewPage.qml"))
            }

            SectionCard {
                id: mistakesCard
                title: "Mistakes"
                readonly property var missed: workout.review.filter(r => r.grade !== "correct")
                visible: missed.length > 0
                spacing: 12
                Repeater {
                    model: mistakesCard.missed
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: modelData.section + (modelData.topic ? "  ·  " + modelData.topic : "")
                            color: Theme.warning
                            font.pixelSize: 11
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.prompt
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.grade === "skipped" ? "Skipped"
                                  : (modelData.grade === "close" ? "Close: " : "You: ") + modelData.given
                            color: page.gradeColor(modelData.grade)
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
                            visible: text !== ""
                            text: modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            SectionCard {
                title: "Recent daily scores"
                visible: StatsStore.revision >= 0 && StatsStore.hasScores("daily")
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores("daily", 30), color: Theme.accent }] : []
                }
            }
        }
    }
}
