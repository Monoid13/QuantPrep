import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Edge & Sizing"
    background: Rectangle { color: Theme.background }

    readonly property string statsKey: "betting"
    readonly property int shotSeconds: 20
    property bool newBest: false
    // Stake for the current offer, in percent of the bankroll.
    property int stake: 0
    property real clockLeft: shotSeconds

    // After each round the outcome stays on screen briefly and input is locked.
    property string outcomeText: ""
    property string outcomeDetail: ""
    property color outcomeColor: Theme.text
    readonly property bool cooling: cooldown.running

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
        stake = 0
        clockLeft = shotSeconds
        game.start()
        page.forceActiveFocus()
    }

    function setStake(percent) {
        stake = Math.max(0, Math.min(game.maxPercent, percent))
    }

    function placeBet() {
        if (game.running && !cooling)
            game.bet(stake / 100)
    }

    function pass() {
        if (game.running && !cooling)
            game.pass()
    }

    function money(v) {
        const r = Math.round(Math.abs(v))
        return (v <= -0.5 ? "−" : "") + "$" + r.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ",")
    }

    function signedMoney(v) {
        return (v >= 0.5 ? "+" : "") + money(v)
    }

    function percent(p, digits) {
        return (p * 100).toFixed(digits === undefined ? 1 : digits) + "%"
    }

    // A Kelly-efficiency score: whole percent, with − for negatives.
    function score(v) {
        const r = Math.round(v)
        return (r < 0 ? "−" : "") + Math.abs(r) + "%"
    }

    function signedPercent(v) {
        const r = Math.round(v * 100)
        return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r) + "%"
    }

    BettingGame {
        id: game
        onSettled: (won, change) => {
            page.outcomeColor = change > 0 ? Theme.accent : change < 0 ? Theme.danger : Theme.textMuted
            page.outcomeText = change === 0 ? "Passed" : page.signedMoney(change)
            page.outcomeDetail = change === 0 ? (won ? "It would have won" : "It would have lost")
                                              : (won ? "It won" : "It lost")
            cooldown.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, efficiency, {
            finalBankroll: bankroll, kellyBankroll: kellyBankroll,
            passedGood: passedGood, tookBad: tookBad, overbets: overbets
        })
    }

    Timer {
        id: cooldown
        interval: 900
        onRunningChanged: if (!running) {
            page.stake = 0
            page.clockLeft = page.shotSeconds
        }
    }

    // Shot clock: running out passes.
    Timer {
        interval: 100
        repeat: true
        running: game.running && game.shotClock && !page.cooling
        onTriggered: {
            page.clockLeft = Math.max(0, page.clockLeft - 0.1)
            if (page.clockLeft <= 0)
                page.pass()
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        if (event.key === Qt.Key_Right)
            page.setStake(page.stake + 1)
        else if (event.key === Qt.Key_Left)
            page.setStake(page.stake - 1)
        else if (event.key === Qt.Key_Up)
            page.setStake(page.stake + 5)
        else if (event.key === Qt.Key_Down)
            page.setStake(page.stake - 5)
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            page.stake > 0 ? page.placeBet() : page.pass()
        else if (event.key === Qt.Key_P || event.key === Qt.Key_0)
            page.pass()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        // Keep the last outcome on screen before the results.
        currentIndex: game.running || (game.finished && page.cooling) ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "You start with $1,000 and get 20 offers. Each is a gamble: work out the chance it wins, "
                      + "compare it with the payout, and choose how much of your bankroll to stake (up to half), "
                      + "or pass. Some offers are good bets, some are bad ones."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "How it's scored"
                Label {
                    Layout.fillWidth: true
                    text: "Not by how much you end with: that is mostly luck. Each stake is judged by the growth "
                          + "it gives your bankroll on average, against the best possible stake (the Kelly "
                          + "stake). Kelly every time scores 100%; passing everything scores 0%; betting far too "
                          + "much scores below 0."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "\"Pays 3 to 1\" means a $1 stake wins $3 (you keep the $1), or loses the $1. The first "
                          + "offers state their chance; later ones need counting with dice, cards and urns."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Switch {
                    Layout.fillWidth: true
                    text: "20-second clock per offer"
                    checked: game.shotClock
                    onToggled: game.shotClock = checked
                }
            }

            RowLayout {
                spacing: 8
                visible: { StatsStore.revision; return StatsStore.hasScores(page.statsKey) }
                StatTile {
                    label: "Best"
                    valueColor: Theme.accent
                    value: { StatsStore.revision; return page.score(StatsStore.best(page.statsKey)) }
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: { StatsStore.revision; return page.score(StatsStore.average(page.statsKey, 10)) }
                }
                StatTile {
                    label: "Played"
                    value: { StatsStore.revision; return StatsStore.plays(page.statsKey) }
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
                anchors.topMargin: 8
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Offer " + Math.min(game.round + (page.cooling ? 0 : 1), game.rounds) + " / " + game.rounds
                        color: Theme.textMuted
                    }
                    Item { Layout.fillWidth: true }
                    Label { text: "Bankroll"; color: Theme.textMuted }
                    Label {
                        text: page.money(game.bankroll)
                        font.pixelSize: 22
                        font.bold: true
                        color: game.bankroll >= game.startBankroll ? Theme.accent : Theme.danger
                    }
                }

                TimerBar {
                    Layout.fillWidth: true
                    visible: game.shotClock
                    timeLeft: page.clockLeft
                    total: page.shotSeconds
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 150
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        visible: !page.cooling
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            text: game.offerText
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: Math.max(16, Math.min(21, play.width * 0.05))
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 12
                            color: Theme.text
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "Pays " + game.payoutText
                            font.pixelSize: 26
                            font.bold: true
                            color: Theme.warning
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "Win $" + (Number.isInteger(game.payout) ? game.payout : game.payout.toFixed(2)) + " for every $1 staked, or lose the $1"
                            font.pixelSize: 13
                            color: Theme.textMuted
                            wrapMode: Text.WordWrap
                        }
                    }

                    ColumnLayout {
                        anchors.centerIn: parent
                        visible: page.cooling
                        spacing: 4
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.outcomeText
                            color: page.outcomeColor
                            font.pixelSize: 52
                            font.bold: true
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.outcomeDetail
                            color: Theme.textMuted
                            font.pixelSize: 16
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: page.stake === 0 ? "Stake 0%: pass"
                                           : "Stake " + page.stake + "% = " + page.money(game.bankroll * page.stake / 100)
                    font.pixelSize: 18
                    font.bold: true
                    color: page.stake === 0 ? Theme.textMuted : Theme.text
                }

                Slider {
                    id: slider
                    Layout.fillWidth: true
                    from: 0
                    to: game.maxPercent
                    stepSize: 1
                    snapMode: Slider.SnapAlways
                    value: page.stake
                    enabled: !page.cooling
                    onMoved: page.setStake(Math.round(value))
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [0, 2, 5, 10, 20, 30]
                        AbstractButton {
                            id: chip
                            required property int modelData
                            Layout.fillWidth: true
                            implicitHeight: 38
                            enabled: !page.cooling
                            onClicked: page.setStake(modelData)
                            background: Rectangle {
                                radius: 10
                                color: page.stake === chip.modelData ? Theme.tint(Theme.accent, 0.2)
                                       : chip.down ? Theme.surfaceHigh : Theme.surface
                                border.color: page.stake === chip.modelData ? Theme.accent : Theme.border
                            }
                            contentItem: Label {
                                text: chip.modelData + "%"
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.pixelSize: 14
                                font.bold: true
                                color: page.stake === chip.modelData ? Theme.accent : Theme.text
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    AccentButton {
                        Layout.preferredWidth: 1
                        implicitHeight: 58
                        outlined: true
                        text: "Pass"
                        font.pixelSize: 18
                        enabled: game.running && !page.cooling
                        onClicked: page.pass()
                    }
                    AccentButton {
                        Layout.preferredWidth: 1
                        implicitHeight: 58
                        text: page.stake > 0 ? "Bet " + page.money(game.bankroll * page.stake / 100) : "Bet"
                        font.pixelSize: 18
                        enabled: game.running && !page.cooling && page.stake > 0
                        onClicked: page.placeBet()
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Kelly efficiency"
                value: page.score(game.efficiency)
                valueColor: game.efficiency >= 0 ? Theme.accent : Theme.danger
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "Best " + (StatsStore.revision, page.score(StatsStore.best(page.statsKey)))
            }

            RowLayout {
                spacing: 10
                StatTile {
                    label: "Your bankroll"
                    value: page.money(game.bankroll)
                    valueColor: game.bankroll >= game.startBankroll ? Theme.accent : Theme.danger
                }
                StatTile {
                    label: "Kelly, same luck"
                    value: page.money(game.kellyBankroll)
                }
            }
            RowLayout {
                spacing: 10
                StatTile {
                    label: "Good bets passed"
                    value: game.passedGood
                    valueColor: game.passedGood > 0 ? Theme.orange : Theme.text
                }
                StatTile {
                    label: "Bad bets taken"
                    value: game.tookBad
                    valueColor: game.tookBad > 0 ? Theme.danger : Theme.text
                }
                StatTile {
                    label: "Over 2× Kelly"
                    value: game.overbets
                    valueColor: game.overbets > 0 ? Theme.danger : Theme.text
                }
            }

            SectionCard {
                title: "The Kelly stake"
                Label {
                    Layout.fillWidth: true
                    text: "Edge = b × p − q per $1 staked, where p is the chance to win, q = 1 − p and the bet pays "
                          + "b to 1. With no edge, pass. Otherwise the stake that grows your bankroll fastest is "
                          + "f* = edge / b: at 60% and even money, 0.2 / 1 = 20%."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Betting less is safe: half Kelly still earns about 75% of the growth with far smaller "
                          + "swings, which is why traders often use it. Betting more is not: at twice Kelly the "
                          + "growth falls to zero, and beyond it the bankroll shrinks on average even though every "
                          + "bet has an edge."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Offers"
                spacing: 12
                Repeater {
                    model: game.history
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        readonly property bool good: modelData.kelly > 0
                        readonly property bool passed: modelData.fraction <= 0
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Label {
                                Layout.fillWidth: true
                                text: (index + 1) + ".  " + modelData.text + " Pays " + modelData.payoutText + "."
                                wrapMode: Text.WordWrap
                                font.pixelSize: 14
                            }
                            Label {
                                Layout.alignment: Qt.AlignTop
                                text: passed ? (modelData.won ? "won" : "lost") : page.signedMoney(modelData.change)
                                color: passed ? Theme.textMuted : modelData.change >= 0 ? Theme.accent : Theme.danger
                                font.bold: !passed
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "p " + page.percent(modelData.p) + "  ·  edge " + page.signedPercent(modelData.ev)
                                  + "  ·  Kelly " + (good ? page.percent(modelData.kelly, 0) : "pass")
                                  + "  ·  you " + (passed ? "pass" : page.percent(modelData.fraction, 0))
                            color: !good ? (passed ? Theme.accent : Theme.danger)
                                   : passed || modelData.fraction > 2 * modelData.kelly ? Theme.orange : Theme.accent
                            font.pixelSize: 12
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.working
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
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.accent }] }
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
