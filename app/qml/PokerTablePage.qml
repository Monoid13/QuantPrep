import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// The poker table: bots, the board, your hand, the coach and your action buttons.
// Portrait: everything in one column with the actions pinned to the bottom.
// Landscape / tablets: the table on the left, your hand, coach and actions on the right.
Page {
    id: page
    title: "Hold'em"
    background: PageBackground {}

    readonly property var st: game.state
    readonly property var seats: st.seats || []
    readonly property var hero: seats.find(s => s.hero) || ({})
    readonly property var others: seats.filter(s => !s.hero)
    readonly property var legal: st.legal || ({})
    readonly property var advice: st.advice || ({})
    readonly property bool awaiting: st.awaitingHero === true
    readonly property bool wide: width > height * 1.1 && width >= 640

    property Component headerActions: Row {
        ToolButton {
            text: page.st.paused ? "▶" : "❚❚"
            font.pixelSize: 16
            onClicked: game.togglePause()
            Accessible.name: page.st.paused ? "Resume" : "Pause"
        }
        ToolButton {
            text: "⋮"
            font.pixelSize: 22
            onClicked: menu.open()
            Menu {
                id: menu
                y: parent.height
                MenuItem { text: "New game"; onTriggered: confirmNew.open() }
                MenuItem { text: "Settings"; onTriggered: page.StackView.view.push(Qt.resolvedUrl("PokerSettingsPage.qml")) }
                MenuItem { text: "Hand history"; onTriggered: page.StackView.view.push(Qt.resolvedUrl("PokerStatsPage.qml")) }
            }
        }
    }

    PokerGame {
        id: game
        active: page.StackView.status === StackView.Active
    }

    Dialog {
        id: confirmNew
        anchors.centerIn: parent

        modal: true
        title: "Start a new game?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: game.newGame()
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "Everyone gets a fresh stack and new opponents. Your stats are kept."
        }
    }

    // ---------- reusable pieces ----------

    component Board: ColumnLayout {
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: ((page.st.street || "").charAt(0).toUpperCase() + (page.st.street || "").slice(1)) + (page.st.blinds ? "  ·  blinds " + page.st.blinds : "")
                      + (page.st.mode === "tournament" ? "  ·  level " + page.st.level : "")
                color: Theme.textMuted
                font.pixelSize: 12
            }
            Item { Layout.fillWidth: true }
            Label {
                text: "Pot " + (page.st.pot || 0)
                color: Theme.warning
                font.bold: true
                font.pixelSize: 16
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: boardRow.implicitHeight + 20
            radius: 14
            color: "#0F3B2A"
            border.color: "#1F6B4C"
            CardRow {
                id: boardRow
                anchors.centerIn: parent
                cards: page.st.board || []
                slots: 5
                cardWidth: Math.min(54, (parent.width - 60) / 5)
            }
        }
    }

    component Opponents: GridLayout {
        columns: page.wide ? 3 : (page.others.length <= 4 ? 2 : 3)
        columnSpacing: 6
        rowSpacing: 6
        Repeater {
            model: page.others
            PokerSeat {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: 100
                seat: modelData
                cardWidth: 22
            }
        }
    }

    component HeroPanel: Rectangle {
        implicitHeight: heroCol.implicitHeight + 24
        radius: Theme.radius
        color: Theme.surface
        border.color: page.hero.toAct ? Theme.warning : page.hero.won > 0 ? Theme.accent : Theme.border
        border.width: page.hero.toAct || page.hero.won > 0 ? 2 : 1

        ColumnLayout {
            id: heroCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                CardRow {
                    cards: page.hero.cards || []
                    cardWidth: 46
                    dimmed: page.hero.folded === true
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        Layout.fillWidth: true
                        text: (page.hero.name || "You") + (page.hero.button ? "  (D)" : "")
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Label {
                        text: (page.hero.position || "") + " · " + (page.hero.stack || 0) + " chips"
                        color: Theme.textMuted
                        font.pixelSize: 13
                    }
                    Label {
                        visible: text !== ""
                        text: page.hero.won > 0 ? "You win " + page.hero.won
                              : page.hero.bet > 0 ? "Bet " + page.hero.bet : (page.hero.flash || "")
                        color: page.hero.won > 0 ? Theme.accent : Theme.warning
                        font.bold: true
                        font.pixelSize: 13
                    }
                    Label {
                        visible: !!page.hero.handName
                        text: page.hero.handName || ""
                        font.pixelSize: 12
                    }
                }
            }

            // Plain-language read of your hand, and the coach's suggestion when it is your turn.
            Label {
                Layout.fillWidth: true
                visible: text !== ""
                text: page.awaiting ? (page.advice.handLine || "")
                      : page.st.heroFolded ? "You folded. Watch what the others had: it is a good way to learn."
                      : (page.st.heroHandLine || "")
                wrapMode: Text.WordWrap
                font.pixelSize: 14
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: page.awaiting
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: 5
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 8
                            radius: 4
                            color: index <= (page.advice.level || 0) ? Theme.blue : Theme.surfaceHigh
                        }
                    }
                }
                Label {
                    text: "Strength: " + (page.advice.strength || "")
                    color: Theme.textMuted
                    font.pixelSize: 12
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: page.awaiting && page.advice.preflop === false
                spacing: 4
                Item {
                    Layout.fillWidth: true
                    implicitHeight: 14
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width
                        height: 10
                        radius: 5
                        color: Theme.surfaceHigh
                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, page.advice.equity || 0))
                            height: parent.height
                            radius: 5
                            color: Theme.blue
                        }
                    }
                    Rectangle {
                        visible: (page.advice.needed || 0) > 0
                        x: parent.width * (page.advice.needed || 0) - 1
                        width: 2
                        height: parent.height
                        color: Theme.text
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Chance to win about " + Math.round((page.advice.equity || 0) * 100) + "%"
                          + ((page.advice.needed || 0) > 0 ? "  ·  needed to call " + Math.round(page.advice.needed * 100) + "%" : "")
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            Rectangle {
                Layout.fillWidth: true
                visible: page.awaiting && page.advice.show === true
                implicitHeight: adviceCol.implicitHeight + 16
                radius: 10
                color: Theme.surfaceHigh
                border.color: Theme.accent
                ColumnLayout {
                    id: adviceCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 8
                    spacing: 4
                    Label {
                        Layout.fillWidth: true
                        text: "Suggested: " + (page.advice.suggestion || "")
                        color: Theme.accent
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        model: page.advice.reasons || []
                        Label {
                            Layout.fillWidth: true
                            text: "• " + modelData
                            color: Theme.textMuted
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
            AccentButton {
                visible: page.awaiting && page.advice.show !== true
                outlined: true
                implicitHeight: 40
                text: "What should I do?"
                onClicked: game.showHint()
            }
        }
    }

    component GradeCard: Rectangle {
        id: gradeCard
        readonly property var g: page.st.grade || ({})
        readonly property color tone: [Theme.accent, Theme.accent, Theme.warning, Theme.orange, Theme.danger][g.level || 0]
        visible: page.st.grade !== undefined
        implicitHeight: gradeCol.implicitHeight + 24
        radius: Theme.radius
        color: Theme.surface
        border.color: tone
        ColumnLayout {
            id: gradeCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            spacing: 4
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: (gradeCard.g.symbol || "") + " " + (gradeCard.g.label || "")
                    color: gradeCard.tone
                    font.bold: true
                    font.pixelSize: 16
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: "COACH · " + (gradeCard.g.street || "").toUpperCase()
                    color: Theme.textMuted
                    font.pixelSize: 11
                    font.bold: true
                }
            }
            Label {
                Layout.fillWidth: true
                text: gradeCard.g.summary || ""
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: (gradeCard.g.evLossBB || 0) > 0.05
                text: "You: " + (gradeCard.g.heroLabel || "") + "  ·  Best: " + (gradeCard.g.bestLabel || "")
                      + "  ·  cost about " + (gradeCard.g.evLossBB || 0).toFixed(1) + " bb"
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: gradeCard.g.lines || []
                Label {
                    Layout.fillWidth: true
                    text: "• " + modelData
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    component LogCard: SectionCard {
        title: "Hand log"
        Repeater {
            model: (page.st.log || []).slice(-12)
            Label {
                Layout.fillWidth: true
                text: modelData
                font.pixelSize: 12
                color: index === 0 ? Theme.textMuted : Theme.text
                wrapMode: Text.WordWrap
            }
        }
    }

    component ActionBar: Rectangle {
        implicitHeight: barCol.implicitHeight + 20
        color: Theme.surface
        border.color: Theme.border

        ColumnLayout {
            id: barCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 10
            spacing: 8

            // The coach's verdict on your last decision, in one line (details are on the table).
            Label {
                Layout.fillWidth: true
                readonly property var g: page.st.grade || ({})
                visible: page.st.grade !== undefined && !page.awaiting
                text: (g.symbol || "") + " " + (g.label || "") + ": " + (g.summary || "")
                color: [Theme.accent, Theme.accent, Theme.warning, Theme.orange, Theme.danger][g.level || 0]
                font.pixelSize: 13
                font.bold: true
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.WordWrap
            }

            // ---- not your turn ----
            ColumnLayout {
                Layout.fillWidth: true
                visible: !page.awaiting
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: Theme.textMuted
                    text: {
                        const go = page.st.gameOver || {}
                        if (go.active)
                            return go.won ? "You won the tournament!" : "Knocked out in place " + go.place + " of " + go.of + "."
                        if (page.st.heroBusted)
                            return "You are out of chips."
                        if (page.st.paused)
                            return "Paused."
                        if (page.st.handOver)
                            return PokerData.settings.autoDeal ? "Next hand starting…" : ""
                        if (page.st.thinkingName)
                            return page.st.thinkingName + " is thinking…"
                        return ""
                    }
                }
                AccentButton {
                    visible: page.st.heroBusted === true
                    text: "Rebuy (" + (page.st.startingStack || 0) + ")"
                    onClicked: game.rebuy()
                }
                AccentButton {
                    visible: page.st.handOver === true && !page.st.heroBusted && !(page.st.gameOver || {}).active
                    text: "Deal next hand"
                    onClicked: game.deal()
                }
                AccentButton {
                    visible: (page.st.gameOver || {}).active === true
                    text: "New game"
                    onClicked: game.newGame()
                }
            }

            // ---- your turn ----
            Label {
                Layout.fillWidth: true
                visible: page.awaiting
                text: page.legal.toCall > 0
                      ? "Pot " + page.legal.pot + "  ·  " + page.legal.toCall + " to call  ·  stack " + page.legal.stack
                      : "Pot " + page.legal.pot + "  ·  no bet to you  ·  stack " + page.legal.stack
                color: Theme.textMuted
                font.pixelSize: 12
                elide: Text.ElideRight
            }
            RowLayout {
                Layout.fillWidth: true
                visible: page.awaiting
                spacing: 6
                PokerActionButton {
                    text: "Fold"
                    caption: page.st.beginner ? "give up" : ""
                    fill: "#4A5468"
                    enabled: !page.legal.canCheck
                    suggested: page.advice.show === true && page.advice.recommended === "fold"
                    onClicked: game.fold()
                }
                PokerActionButton {
                    text: page.legal.toCall > 0
                          ? (page.legal.toCall >= page.legal.stack ? "Call all-in " : "Call ") + page.legal.toCall
                          : "Check"
                    caption: page.st.beginner ? (page.legal.toCall > 0 ? "match the bet" : "pass for free") : ""
                    fill: Theme.accent
                    suggested: page.advice.show === true && page.advice.recommended === "call"
                    onClicked: game.checkOrCall()
                }
                PokerActionButton {
                    visible: page.legal.canBet === true || page.legal.canRaise === true
                    text: game.amount >= page.legal.maxTo ? "All-in " + page.legal.maxTo
                          : (page.legal.canBet ? "Bet " : "Raise to ") + game.amount
                    caption: page.st.beginner ? (page.legal.canBet ? "put chips in" : "bet more") : ""
                    fill: Theme.warning
                    suggested: page.advice.show === true && page.advice.recommended === "raise"
                    onClicked: game.betOrRaise()
                }
            }
            Flow {
                Layout.fillWidth: true
                visible: page.awaiting && (page.legal.canBet === true || page.legal.canRaise === true)
                spacing: 6
                Repeater {
                    model: page.st.presets || []
                    Rectangle {
                        width: presetLabel.implicitWidth + 22
                        height: 32
                        radius: 16
                        color: game.amount === modelData.value ? Theme.tint(Theme.warning, 0.25) : Theme.surfaceHigh
                        border.color: game.amount === modelData.value ? Theme.warning : Theme.border
                        Label {
                            id: presetLabel
                            anchors.centerIn: parent
                            text: modelData.label
                            font.pixelSize: 13
                            font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: game.amount = modelData.value
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                // Short landscape screens keep the size presets but drop the slider to save height.
                visible: page.awaiting && (page.legal.canBet === true || page.legal.canRaise === true)
                         && (!page.wide || page.height >= 520)
                spacing: 6
                RoundButton {
                    text: "−"
                    onClicked: game.amount = game.amount - (page.legal.step || 1)
                }
                Slider {
                    Layout.fillWidth: true
                    from: page.legal.minTo || 0
                    to: Math.max(page.legal.minTo || 0, page.legal.maxTo || 1)
                    stepSize: 1
                    value: game.amount
                    onMoved: game.amount = Math.round(value)
                }
                RoundButton {
                    text: "+"
                    onClicked: game.amount = game.amount + (page.legal.step || 1)
                }
            }
        }
    }

    // ---------- layout ----------

    Item {
        anchors.fill: parent
        visible: page.st.ready === true || page.st.heroBusted === true

        // Portrait
        ColumnLayout {
            anchors.fill: parent
            visible: !page.wide
            spacing: 0

            PageColumn {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10
                Opponents { Layout.fillWidth: true }
                Board { Layout.fillWidth: true }
                HeroPanel { Layout.fillWidth: true }
                GradeCard { Layout.fillWidth: true }
                LogCard { Layout.fillWidth: true }
            }
            ActionBar { Layout.fillWidth: true }
        }

        // Landscape / tablet
        RowLayout {
            anchors.fill: parent
            anchors.margins: 8
            visible: page.wide
            spacing: 10

            PageColumn {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10
                Opponents { Layout.fillWidth: true }
                Board { Layout.fillWidth: true }
                LogCard { Layout.fillWidth: true }
            }
            ColumnLayout {
                Layout.fillWidth: false
                Layout.preferredWidth: Math.min(420, page.width * 0.45)
                Layout.fillHeight: true
                spacing: 0
                PageColumn {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10
                    HeroPanel { Layout.fillWidth: true }
                    GradeCard { Layout.fillWidth: true }
                }
                ActionBar { Layout.fillWidth: true }
            }
        }
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: page.st.ready !== true && page.st.heroBusted !== true
    }
}
