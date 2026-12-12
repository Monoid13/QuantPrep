import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// ETF arbitrage: an ETF holds one share of each of three stocks. Its quote lags the stocks; trade the gap.
Page {
    id: page
    title: "ETF Arbitrage"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    property string message: ""
    readonly property bool inGame: sim.running

    function handleBack() {
        if (sim.running) {
            sim.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        sim.start()
    }

    function dollars(v) {
        const r = Math.round(v) // sign from the rounded value, so a tiny loss shows as "$0"
        return (r < 0 ? "−$" : "$") + Math.abs(r)
    }

    function signed(n) {
        return (n > 0 ? "+" : "") + n
    }

    EtfTrader {
        id: sim
        onGameOver: page.newBest = StatsStore.record("etf", pnlIfClosed, { trades: trades })
        onRejected: (reason) => {
            page.message = reason
            messageTimer.restart()
        }
    }

    Timer {
        id: messageTimer
        interval: 1500
        onTriggered: page.message = ""
    }

    readonly property var etf: sim.instruments.length === 4 ? sim.instruments[3] : null
    // Edge in cents per lot from buying one side and selling the other right now.
    readonly property real buyEtfEdge: etf ? Math.round((sim.basketBid - etf.ask) * 100) : 0
    readonly property real sellEtfEdge: etf ? Math.round((etf.bid - sim.basketAsk) * 100) : 0

    StackLayout {
        anchors.fill: parent
        currentIndex: sim.running ? 1 : sim.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "etf"
                statsKey: "etf"
                format: page.dollars
                formatAverage: page.dollars
                description: "Two minutes of live quotes on three stocks and an ETF that holds one share of each. "
                             + "When a stock jumps, the ETF's market maker is slow to follow, so for a moment you can buy "
                             + "the ETF below the stocks (or sell it above). Trade the gap and stay hedged."
            }
            SectionCard {
                title: "Options"
                Switch {
                    Layout.fillWidth: true
                    text: "Show the basket price"
                    checked: sim.showBasket
                    onToggled: sim.showBasket = checked
                }
                Label {
                    Layout.fillWidth: true
                    text: "The three stocks' prices added up, with the arbitrage it points to."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            SectionCard {
                title: "Rules"
                Label {
                    Layout.fillWidth: true
                    text: "• Tap Buy to pay the ask, Sell to hit the bid. One lot is 100 shares, so 1¢ is $1.\n"
                          + "• Arbitrage: buy the ETF and sell each stock (or the reverse) when the ETF's ask is below "
                          + "the stocks' bids added up.\n"
                          + "• Delta is your exposure to each stock: its position plus the ETF position. Keep it "
                          + "near zero, or the market moves your P&L.\n"
                          + "• Positions are limited to ±" + sim.positionLimit + " lots. At the end everything is "
                          + "closed at the market, paying the spread."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Trading ----
        Item {
            ColumnLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
                spacing: 8

                TimerBar {
                    Layout.fillWidth: true
                    timeLeft: sim.timeLeft
                    total: sim.durationSeconds
                }

                RowLayout {
                    spacing: 8
                    StatTile {
                        label: "P&L if closed"
                        value: page.dollars(sim.pnlIfClosed)
                        valueColor: sim.pnlIfClosed >= 0 ? Theme.accent : Theme.danger
                    }
                    StatTile { label: "Trades"; value: sim.trades }
                    StatTile {
                        label: "Total |delta|"
                        value: sim.grossDelta
                        valueColor: sim.grossDelta === 0 ? Theme.text : Theme.orange
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: page.message !== "" ? page.message
                          : !sim.showBasket ? " "
                          : page.buyEtfEdge > 0 ? "ETF cheap: buy ETF, sell stocks (+" + page.buyEtfEdge + "¢)"
                          : page.sellEtfEdge > 0 ? "ETF rich: sell ETF, buy stocks (+" + page.sellEtfEdge + "¢)"
                          : "No arbitrage"
                    color: page.message !== "" ? Theme.danger
                           : (page.buyEtfEdge > 0 || page.sellEtfEdge > 0) ? Theme.accent : Theme.textMuted
                    font.bold: true
                    font.pixelSize: 13
                }

                Repeater {
                    model: sim.instruments
                    Rectangle {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.maximumHeight: 96
                        Layout.minimumHeight: 64
                        radius: 12
                        color: modelData.etf ? Theme.tint(Theme.blue, 0.1) : Theme.surface
                        border.color: modelData.etf ? Theme.blue : Theme.border

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 8
                            ColumnLayout {
                                Layout.preferredWidth: 78
                                spacing: 0
                                Label { text: modelData.name; font.bold: true; font.pixelSize: 16 }
                                Label {
                                    text: "pos " + page.signed(modelData.position)
                                          + (modelData.etf ? "" : "  Δ " + page.signed(modelData.delta))
                                    color: !modelData.etf && modelData.delta !== 0 ? Theme.orange : Theme.textMuted
                                    font.pixelSize: 12
                                }
                            }
                            AccentButton {
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                                fill: Theme.danger
                                textColor: Theme.highlightInk
                                cornerRadius: Theme.radiusSmall
                                focusPolicy: Qt.NoFocus
                                text: "Sell " + modelData.bid.toFixed(2)
                                font.pixelSize: 15
                                onClicked: sim.trade(index, false)
                            }
                            AccentButton {
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                                cornerRadius: Theme.radiusSmall
                                focusPolicy: Qt.NoFocus
                                text: "Buy " + modelData.ask.toFixed(2)
                                font.pixelSize: 15
                                onClicked: sim.trade(index, true)
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    visible: sim.showBasket
                    implicitHeight: 44
                    radius: 12
                    color: Theme.surfaceHigh
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        Label { text: "Basket"; font.bold: true; color: Theme.textMuted }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: sim.basketBid.toFixed(2) + "  /  " + sim.basketAsk.toFixed(2)
                            color: Theme.textMuted
                            font.bold: true
                        }
                    }
                }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: sim.reset()

            ResultHeader {
                label: "P&L after closing out"
                value: page.dollars(sim.pnlIfClosed)
                valueColor: sim.pnlIfClosed >= 0 ? Theme.accent : Theme.danger
                highlight: page.newBest
                caption: sim.trades + " trades"
            }
            SectionCard {
                title: "P&L through the session"
                LineChart {
                    Layout.fillWidth: true
                    referenceValue: 0
                    series: [{ values: sim.pnlHistory, color: Theme.accent }]
                }
                Label {
                    Layout.fillWidth: true
                    text: "A steady climb means hedged arbitrage. Swings mean open delta: you were betting on "
                          + "the stocks, not trading the gap."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            SectionCard {
                title: "Recent sessions"
                LineChart {
                    Layout.fillWidth: true
                    referenceValue: 0
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores("etf", 30), color: Theme.blue }] : []
                }
            }
        }
    }
}
