import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// One poker drill: a question, a way to answer suited to its kind, then the explanation.
Page {
    id: page
    property string kind: "preflop"
    title: "Drill"
    background: PageBackground {}

    readonly property var q: drill.question
    readonly property var r: drill.result
    readonly property bool answered: r.correct !== undefined
    property int guess: 50
    property int outs: 0

    PokerDrill {
        id: drill
        kind: page.kind
        onQuestionChanged: { page.guess = 50; page.outs = 0 }
    }

    component Choice: AccentButton {
        property int value: 0
        readonly property bool picked: page.answered && page.r.answer === value
        readonly property bool isRight: page.answered && value === page.r.answerInt
        Layout.fillWidth: true
        outlined: !picked && !isRight
        fill: isRight || (picked && page.r.correct) ? Theme.accent : picked ? Theme.danger : Theme.surfaceHigh
        enabled: !page.answered || picked || isRight
        onClicked: if (!page.answered) drill.answer(value)
    }

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: page.q.prompt || ""
            wrapMode: Text.WordWrap
            font.pixelSize: 17
        }

        // Preflop: your hand and the situation
        SectionCard {
            visible: page.kind === "preflop"
            RowLayout {
                spacing: 12
                CardRow { cards: page.q.hero || []; cardWidth: 52 }
                ColumnLayout {
                    Label { text: page.q.hand || ""; font.bold: true; font.pixelSize: 18 }
                    Label {
                        text: "You are " + (page.q.heroPos || "")
                              + (page.q.openerPos ? " · " + page.q.openerPos + " opened" : " · folded to you")
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // Equity / pot odds / outs: hero, villain and board
        SectionCard {
            visible: page.kind === "equity" || page.kind === "outs" || (page.kind === "potodds" && (page.q.hero || []).length > 0)
            GridLayout {
                columns: 2
                columnSpacing: 12
                rowSpacing: 8
                Label { visible: (page.q.hero || []).length > 0; text: "You"; color: Theme.textMuted }
                CardRow { visible: (page.q.hero || []).length > 0; cards: page.q.hero || []; cardWidth: 44 }
                Label { visible: (page.q.villain || []).length > 0; text: "Opponent"; color: Theme.textMuted }
                CardRow { visible: (page.q.villain || []).length > 0; cards: page.q.villain || []; cardWidth: 44 }
                Label { visible: (page.q.board || []).length > 0; text: "Board"; color: Theme.textMuted }
                CardRow { visible: (page.q.board || []).length > 0; cards: page.q.board || []; cardWidth: 44 }
            }
        }

        // Showdown: every player's hand and the board
        SectionCard {
            visible: page.kind === "showdown"
            Label { text: "Board"; color: Theme.textMuted }
            CardRow { cards: page.q.board || []; cardWidth: 44 }
            Repeater {
                model: page.q.hands || []
                RowLayout {
                    spacing: 10
                    Label { text: "Player " + (index + 1); Layout.preferredWidth: 70; color: Theme.textMuted }
                    CardRow { cards: modelData; cardWidth: 44 }
                }
            }
        }

        // ---- answers ----
        GridLayout {
            Layout.fillWidth: true
            visible: page.kind === "preflop"
            columns: 3
            columnSpacing: 8
            Repeater {
                model: page.q.choices || []
                Choice {
                    text: modelData.label
                    value: modelData.value
                    fill: page.answered && value === page.r.best ? Theme.accent
                          : page.answered && page.r.answer === value ? (page.r.correct ? Theme.accent : Theme.danger)
                          : Theme.surfaceHigh
                    outlined: !(page.answered && (value === page.r.best || page.r.answer === value))
                    enabled: !page.answered || value === page.r.best || page.r.answer === value
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            visible: page.kind === "potodds"
            columns: 2
            columnSpacing: 8
            rowSpacing: 8
            Repeater {
                model: page.q.options || []
                Choice { text: modelData + "%"; value: modelData }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            visible: page.kind === "showdown"
            columns: 2
            columnSpacing: 8
            rowSpacing: 8
            Repeater {
                model: (page.q.hands || []).length
                Choice { text: "Player " + (index + 1); value: index }
            }
            Choice { text: "Split pot"; value: -1 }
        }

        SectionCard {
            visible: page.kind === "equity"
            title: "Your equity"
            RowLayout {
                Layout.fillWidth: true
                Slider {
                    id: equitySlider
                    Layout.fillWidth: true
                    from: 0
                    to: 100
                    stepSize: 1
                    value: page.guess
                    enabled: !page.answered
                    onMoved: page.guess = Math.round(value)
                }
                Label { text: (page.answered ? page.r.answer : page.guess) + "%"; font.bold: true; font.pixelSize: 18 }
            }
            AccentButton {
                visible: !page.answered
                text: "Submit"
                onClicked: drill.answer(page.guess)
            }
        }

        SectionCard {
            visible: page.kind === "outs"
            title: "How many outs?"
            RowLayout {
                spacing: 10
                RoundButton { text: "−"; enabled: !page.answered && page.outs > 0; onClicked: page.outs-- }
                Label {
                    Layout.preferredWidth: 50
                    horizontalAlignment: Text.AlignHCenter
                    text: page.answered ? page.r.answer : page.outs
                    font.pixelSize: 26
                    font.bold: true
                }
                RoundButton { text: "+"; enabled: !page.answered && page.outs < 25; onClicked: page.outs++ }
                AccentButton {
                    visible: !page.answered
                    text: "Submit"
                    onClicked: drill.answer(page.outs)
                }
            }
        }

        // ---- result ----
        SectionCard {
            visible: page.answered
            Label {
                text: page.r.correct ? "✓ Correct" : "✗ Not quite"
                color: page.r.correct ? Theme.accent : Theme.danger
                font.bold: true
                font.pixelSize: 18
            }
            Label {
                text: "Score " + (page.r.score || 0) + "  ·  streak " + (page.r.streak || 0) + "  ·  best " + (page.r.bestStreak || 0)
                color: Theme.textMuted
                font.pixelSize: 12
            }
            Repeater {
                model: page.r.explanation || []
                Label {
                    Layout.fillWidth: true
                    text: modelData
                    wrapMode: Text.WordWrap
                }
            }
        }

        AccentButton {
            visible: page.answered
            text: "Next question"
            onClicked: drill.next()
        }
    }
}
