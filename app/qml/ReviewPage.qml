import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Review Mistakes: wrong answers come back on a Leitner schedule (after 1, 3 and 7 days).
Page {
    id: page
    title: "Review Mistakes"
    background: Rectangle { color: Theme.background }

    readonly property var deck: MistakeDeck.revision >= 0 ? MistakeDeck.summary(StatsStore.today) : ({})
    readonly property bool inGame: session.running

    function handleBack() {
        if (session.running) {
            play.revealing = false
            session.reset()
            return true
        }
        return false
    }

    function begin(early) {
        play.revealing = false
        if (session.start(early))
            page.forceActiveFocus()
    }

    // "2026-12-14" -> "Mon 14 Dec"
    function shortDate(iso) {
        const parts = iso.split("-")
        if (parts.length !== 3)
            return iso
        const d = new Date(Number(parts[0]), Number(parts[1]) - 1, Number(parts[2]))
        return ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"][d.getDay()] + " " + d.getDate() + " "
               + ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"][d.getMonth()]
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    ReviewSession {
        id: session
    }

    Dialog {
        id: confirmClear
        anchors.centerIn: parent
        modal: true
        title: "Clear the deck?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: MistakeDeck.clear()
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "All " + page.deck.total + " saved mistakes, mastered ones included, will be deleted. "
                  + "Game scores and the daily streak are kept."
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (play.handleKey(event))
            event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: session.running || (session.finished && play.revealing) ? 1 : session.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: page.deck.due > 0
                         ? (page.deck.due > 20 ? "Review 20 of " + page.deck.due + " due" : "Review " + page.deck.due + " due")
                         : page.deck.active > 0 ? "Practise early" : ""
            onPrimaryClicked: page.begin(page.deck.due === 0)

            GameHeader {
                gameKey: "review"
                description: "Questions you got wrong come back after 1, 3 and 7 days. Get one right three times and it's mastered."
            }

            Label {
                Layout.fillWidth: true
                visible: page.deck.total === 0
                text: "No mistakes saved yet. Wrong answers from 80 in 8, Number Sequences, Quick Estimates, "
                      + "Probability & EV, Stats Sprint, Options Basics, Order Book and the Daily Workout land here."
                color: Theme.text
                wrapMode: Text.WordWrap
            }

            RowLayout {
                visible: page.deck.total > 0
                spacing: 8
                StatTile { label: "Due today"; value: page.deck.due; valueColor: Theme.warning }
                StatTile { label: "In deck"; value: page.deck.active }
                StatTile { label: "Mastered"; value: page.deck.retired; valueColor: Theme.accent }
            }

            SectionCard {
                title: "Boxes"
                visible: page.deck.active > 0
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Repeater {
                        model: page.deck.boxes
                        Rectangle {
                            required property int modelData
                            required property int index
                            visible: modelData > 0
                            Layout.fillWidth: true
                            Layout.preferredWidth: modelData
                            implicitHeight: 10
                            radius: 3
                            color: [Theme.danger, Theme.warning, Theme.accent][index]
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: page.deck.boxes
                        Label {
                            required property int modelData
                            required property int index
                            Layout.fillWidth: true
                            horizontalAlignment: index === 0 ? Text.AlignLeft : index === 2 ? Text.AlignRight : Text.AlignHCenter
                            text: "Box " + (index + 1) + ": " + modelData
                            color: [Theme.danger, Theme.warning, Theme.accent][index]
                            font.pixelSize: 13
                            font.bold: true
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Box 1 comes back the next day, box 2 after 3 days, box 3 after 7."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "By game"
                visible: page.deck.games.length > 0
                spacing: 6
                Repeater {
                    model: page.deck.games
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            // Cards saved from a game carry its key ("eighty"); show the game's name.
                            readonly property var game: GameCatalog.find(modelData.name)
                            text: game ? game.name : modelData.name
                            elide: Text.ElideRight
                        }
                        Label { text: modelData.count; color: Theme.textMuted; font.bold: true }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                visible: page.deck.due === 0 && page.deck.nextDue !== ""
                horizontalAlignment: Text.AlignHCenter
                text: "Nothing due today. Next due: " + page.shortDate(page.deck.nextDue)
                      + ". Practising early doesn't change the schedule."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Settings"
                Switch {
                    Layout.fillWidth: true
                    text: "Save new mistakes"
                    checked: MistakeDeck.collecting
                    onToggled: MistakeDeck.collecting = checked
                }
                Label {
                    Layout.fillWidth: true
                    text: "Only wrong answers are saved: not skips or near misses. Zetamac, Fermi Markets and "
                          + "Pattern Matrix are left out; Fermi questions in the Daily Workout are included. The deck keeps up to 300 cards."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                AccentButton {
                    visible: page.deck.total > 0
                    implicitHeight: 48
                    variant: "outlined"
                    outlineTextColor: Theme.danger
                    font.pixelSize: 14
                    text: "Clear deck…"
                    onClicked: confirmClear.open()
                }
            }
        }

        // ---- Playing ----
        DrillPlay {
            id: play
            runner: session
            allowRemove: !session.early
            heading: "Card " + Math.min(session.index + (revealing ? 0 : 1), session.total) + " / " + session.total
                     + (shown.section ? "  ·  " + shown.section : "")
            scoreText: session.early ? "Practice" : "✓ " + session.correct
            onRemoveRequested: {
                MistakeDeck.remove(session.last.cardId)
                play.proceed()
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: !session.early && page.deck.due > 0 ? "Review " + page.deck.due + " more" : ""
            secondaryText: "Back to deck"
            onPrimaryClicked: page.begin(false)
            onSecondaryClicked: {
                play.revealing = false
                session.reset()
            }

            ResultHeader {
                label: session.early ? "Practice: right answers" : "Right answers"
                value: session.correct + " / " + session.total
                highlight: session.total > 0 && session.correct === session.total
                badge: highlight ? "✓ All right" : ""
            }

            RowLayout {
                visible: !session.early
                spacing: 8
                StatTile { label: "Moved up"; value: session.promoted; valueColor: Theme.warning }
                StatTile { label: "Mastered"; value: session.mastered; valueColor: Theme.accent }
                StatTile { label: "Back to box 1"; value: session.relapsed; valueColor: Theme.danger }
            }
            Label {
                Layout.fillWidth: true
                visible: session.early
                horizontalAlignment: Text.AlignHCenter
                text: "Practice only, schedule unchanged."
                color: Theme.textMuted
            }

            SectionCard {
                title: "Review"
                visible: session.review.length > 0
                spacing: 12
                Repeater {
                    model: session.review
                    ColumnLayout {
                        required property var modelData
                        required property int index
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
                            text: (index + 1) + ".  " + modelData.prompt
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        // One under the other: answers to choice questions can be long.
                        Label {
                            Layout.fillWidth: true
                            text: "Answer " + modelData.answer + (modelData.grade === "correct" ? "  ✓" : "")
                            color: Theme.accent
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: modelData.grade !== "correct"
                            text: modelData.grade === "skipped" ? "Skipped"
                                  : (modelData.grade === "close" ? "Close: " : "You: ") + modelData.given
                            color: page.gradeColor(modelData.grade)
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
