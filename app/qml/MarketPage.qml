import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Market making: quote a bid and an ask on a hidden total; counterparties trade with you each round.
Page {
    id: page
    title: "Market Making"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    property real bid: 0
    property real ask: 0
    property bool showFair: false
    readonly property real width_: ask - bid

    function handleBack() {
        if (market.running) {
            market.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        market.start()
        // An even number of ticks wide, about half the maximum, so the quote centres exactly on the mid.
        const halfTicks = Math.max(1, Math.round(market.maxWidth / 4 / market.tick))
        bid = market.suggestedMid - halfTicks * market.tick
        ask = market.suggestedMid + halfTicks * market.tick
    }

    function price(v) {
        return (Math.round(v * 2) / 2).toFixed(v % 1 === 0 ? 0 : 1)
    }

    function money(v) {
        // Sign from the rounded value, so a tiny loss never shows as "−0".
        const r = Math.round(v * 10) / 10
        const s = Math.abs(r).toFixed(r % 1 === 0 ? 0 : 1)
        return (r < 0 ? "−" : r > 0 ? "+" : "") + s
    }

    function shift(delta) {
        bid += delta
        ask += delta
    }

    function widen(delta) {
        // Widen or tighten around the middle, keeping prices on the tick.
        const w = Math.max(market.tick, Math.min(market.maxWidth, width_ + delta))
        if (Math.abs(w - width_) < 1e-9)
            return
        if (delta > 0) {
            if (Math.round(width_ / market.tick) % 2 === 0) ask += market.tick; else bid -= market.tick
        } else {
            if (Math.round(width_ / market.tick) % 2 === 0) bid += market.tick; else ask -= market.tick
        }
    }

    MarketMaker {
        id: market
        onGameOver: page.newBest = StatsStore.record("market", finalPnl, { title: title, value: trueValue })
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: market.running ? 1 : market.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "Make a market on a hidden total, like the trading-interview game. Each round you quote a "
                      + "bid (where you buy) and an ask (where you sell). Then traders hit you, and one more item "
                      + "is revealed. At the end your position settles at the true total."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }
            SectionCard {
                title: "Who you trade with"
                Label {
                    Layout.fillWidth: true
                    text: "• A sharp trader who already knows the next item. They turn up most rounds and pick off "
                          + "quotes that are off fair value.\n"
                          + "• Customers who trade at random, and less often the wider your spread. They are "
                          + "where you make money."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Centre your quote on fair value: what is revealed plus the expected value of what is "
                          + "still hidden. Choose the width: too tight and the sharp eats you, too wide and "
                          + "customers go elsewhere."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            SectionCard {
                title: "Practice aid"
                Switch {
                    Layout.fillWidth: true
                    text: "Show fair value while playing"
                    checked: page.showFair
                    onToggled: page.showFair = checked
                }
                RowLayout {
                    spacing: 8
                    visible: { StatsStore.revision; return StatsStore.hasScores("market") }
                    StatTile {
                        label: "Best P&L"
                        valueColor: Theme.accent
                        value: { StatsStore.revision; return page.money(StatsStore.best("market")) }
                    }
                    StatTile {
                        label: "Avg (last 10)"
                        value: { StatsStore.revision; return page.money(StatsStore.average("market", 10)) }
                    }
                    StatTile {
                        label: "Played"
                        value: { StatsStore.revision; return StatsStore.plays("market") }
                    }
                }
            }
            AccentButton {
                text: "Deal a market"
                onClicked: page.begin()
            }
        }

        // ---- Playing ----
        PageColumn {
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: market.title
                    font.pixelSize: 20
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    text: market.description
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            // Revealed and hidden items
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: market.items
                    Rectangle {
                        required property int index
                        readonly property bool shown: index < market.revealed.length
                        width: 40
                        height: market.cards ? 54 : 40
                        radius: market.cards ? 6 : 8
                        color: shown ? (market.cards ? "#F4F1EA" : Theme.text) : Theme.surfaceHigh
                        border.color: shown ? "transparent" : Theme.border
                        Label {
                            anchors.centerIn: parent
                            text: parent.shown ? market.revealed[parent.index] : "?"
                            color: parent.shown ? "#10141C" : Theme.textMuted
                            font.pixelSize: 18
                            font.bold: true
                        }
                    }
                }
            }

            RowLayout {
                spacing: 8
                StatTile { label: "Round"; value: Math.min(market.round + 1, market.items) + " / " + market.items }
                StatTile {
                    label: "Position"
                    value: (market.position > 0 ? "+" : "") + market.position
                    valueColor: market.position > 0 ? Theme.accent : market.position < 0 ? Theme.danger : Theme.text
                }
                StatTile {
                    label: page.showFair ? "Fair value" : "Cash"
                    value: page.showFair ? market.fairValue.toFixed(2) : page.money(market.cash)
                }
            }

            // Last round's trades
            SectionCard {
                id: lastCard
                title: "Round " + market.history.length
                visible: market.history.length > 0
                readonly property var lastRound: market.history.length > 0 ? market.history[market.history.length - 1] : null
                Label {
                    visible: lastCard.lastRound !== null && lastCard.lastRound.trades.length === 0
                    text: "No trades."
                    color: Theme.textMuted
                }
                Repeater {
                    model: lastCard.lastRound ? lastCard.lastRound.trades : []
                    Label {
                        required property var modelData
                        Layout.fillWidth: true
                        text: modelData.who + (modelData.quantity < 0 ? " bought " : " sold ") + Math.abs(modelData.quantity)
                              + " from you at " + page.price(modelData.price)
                        color: modelData.who === "Sharp" ? Theme.orange : Theme.text
                    }
                }
                Label {
                    visible: lastCard.lastRound !== null
                    text: lastCard.lastRound ? "Revealed: " + lastCard.lastRound.revealed : ""
                    color: Theme.blue
                    font.bold: true
                }
            }

            SectionCard {
                title: "Your quote"
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label { Layout.alignment: Qt.AlignHCenter; text: "BID"; color: Theme.textMuted; font.pixelSize: 12 }
                        Label { Layout.alignment: Qt.AlignHCenter; text: page.price(page.bid); font.pixelSize: 34; font.bold: true; color: Theme.accent }
                    }
                    Label { text: "@"; color: Theme.textMuted; font.pixelSize: 22 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label { Layout.alignment: Qt.AlignHCenter; text: "ASK"; color: Theme.textMuted; font.pixelSize: 12 }
                        Label { Layout.alignment: Qt.AlignHCenter; text: page.price(page.ask); font.pixelSize: 34; font.bold: true; color: Theme.danger }
                    }
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "Width " + page.price(page.width_) + "  (max " + page.price(market.maxWidth) + ")"
                    color: Theme.textMuted
                    font.pixelSize: 13
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [-5, -1, -0.5, 0.5, 1, 5]
                        AccentButton {
                            required property real modelData
                            Layout.preferredWidth: 1
                            implicitWidth: 40
                            implicitHeight: 44
                            outlined: true
                            text: (modelData > 0 ? "+" : "−") + page.price(Math.abs(modelData))
                            font.pixelSize: 14
                            onClicked: page.shift(modelData)
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    AccentButton {
                        implicitHeight: 44
                        outlined: true
                        text: "Tighter"
                        font.pixelSize: 14
                        enabled: page.width_ > market.tick + 1e-9
                        onClicked: page.widen(-market.tick)
                    }
                    AccentButton {
                        implicitHeight: 44
                        outlined: true
                        text: "Wider"
                        font.pixelSize: 14
                        enabled: page.width_ < market.maxWidth - 1e-9
                        onClicked: page.widen(market.tick)
                    }
                }
                AccentButton {
                    text: "Quote " + page.price(page.bid) + " @ " + page.price(page.ask)
                    onClicked: market.quote(page.bid, page.ask)
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "P&L · " + market.title
                value: page.money(market.finalPnl)
                valueColor: market.finalPnl >= 0 ? Theme.accent : Theme.danger
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "True total " + market.trueValue + "  ·  final position "
                                        + (market.position > 0 ? "+" : "") + market.position
            }

            SectionCard {
                title: "Round by round"
                spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.preferredWidth: 26; text: "#"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.fillWidth: true; text: "Your quote"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: "Fair"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.preferredWidth: 48; horizontalAlignment: Text.AlignRight; text: "Traded"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.preferredWidth: 30; horizontalAlignment: Text.AlignRight; text: "Then"; color: Theme.textMuted; font.pixelSize: 12 }
                }
                Repeater {
                    model: market.history
                    RowLayout {
                        required property var modelData
                        required property int index
                        readonly property bool offFair: modelData.fair < modelData.bid || modelData.fair > modelData.ask
                        Layout.fillWidth: true
                        Label { Layout.preferredWidth: 26; text: index + 1; color: Theme.textMuted }
                        Label {
                            Layout.fillWidth: true
                            text: page.price(modelData.bid) + " @ " + page.price(modelData.ask)
                            color: parent.offFair ? Theme.orange : Theme.text
                        }
                        Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: modelData.fair.toFixed(1); color: Theme.textMuted }
                        Label {
                            Layout.preferredWidth: 48
                            horizontalAlignment: Text.AlignRight
                            text: modelData.net === 0 ? (modelData.trades.length ? "flat" : "—") : (modelData.net > 0 ? "+" : "") + modelData.net
                            color: modelData.net > 0 ? Theme.accent : modelData.net < 0 ? Theme.danger : Theme.textMuted
                        }
                        Label { Layout.preferredWidth: 30; horizontalAlignment: Text.AlignRight; text: modelData.revealed; font.bold: true }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Orange quotes did not contain the fair value: the sharp trader's favourite."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "How fair value works"
                Label {
                    Layout.fillWidth: true
                    text: market.cards
                          ? "Fair = revealed cards + hidden cards × the average of the cards left in the deck "
                            + "(a full deck adds up to 364, so 7 per card on average)."
                          : "Fair = revealed dice + 3.5 for every hidden die."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Recent P&L"
                LineChart {
                    Layout.fillWidth: true
                    referenceValue: 0
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores("market", 30), color: Theme.accent }] }
                }
            }

            AccentButton {
                text: "New market"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Back to set-up"
                onClicked: market.reset()
            }
        }
    }
}
