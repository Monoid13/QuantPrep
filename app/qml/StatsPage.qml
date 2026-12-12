import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Progress"
    background: Rectangle { color: Theme.background }

    readonly property bool hasZetamac: StatsStore.revision >= 0 && StatsStore.hasScores("zetamac")

    // Glides back to the top when the Progress tab is tapped again.
    function scrollToTop() {
        body.scrollToTop()
    }

    PageColumn {
        id: body
        anchors.fill: parent

        SectionCard {
            id: dailyCard
            title: "Daily workout"
            readonly property var daily: StatsStore.revision >= 0 ? StatsStore.dailySummary(StatsStore.today) : ({})
            RowLayout {
                spacing: 8
                StatTile { label: "Current streak"; value: dailyCard.daily.streak; valueColor: Theme.accent }
                StatTile { label: "Best streak"; value: dailyCard.daily.bestStreak }
                StatTile { label: "Days"; value: dailyCard.daily.days }
            }
        }
        ScoreSection {
            title: "Daily workout scores"
            entries: [{ key: "daily", name: "", color: Theme.accent }]
            format: (v) => Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
            formatAverage: (v) => v.toFixed(1)
        }
        SectionCard {
            id: deckCard
            title: "Review deck"
            readonly property var deck: MistakeDeck.revision >= 0 ? MistakeDeck.summary(StatsStore.today) : ({})
            RowLayout {
                spacing: 8
                StatTile { label: "Due"; value: deckCard.deck.due; valueColor: Theme.warning }
                StatTile { label: "In deck"; value: deckCard.deck.active }
                StatTile { label: "Mastered"; value: deckCard.deck.retired; valueColor: Theme.accent }
            }
            AccentButton {
                implicitHeight: 44
                font.pixelSize: 15
                outlined: true
                text: "Open review"
                onClicked: page.StackView.view.push(Qt.resolvedUrl("ReviewPage.qml"))
            }
        }

        SectionCard {
            title: "Zetamac Arithmetic"

            Label {
                visible: !page.hasZetamac
                text: "No games played yet."
                color: Theme.textMuted
            }
            RowLayout {
                visible: page.hasZetamac
                spacing: 8
                StatTile {
                    label: "Best"
                    valueColor: Theme.accent
                    value: StatsStore.revision >= 0 ? StatsStore.best("zetamac").toFixed(0) : ""
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: StatsStore.revision >= 0 ? StatsStore.average("zetamac", 10).toFixed(1) : ""
                }
                StatTile {
                    label: "Played"
                    value: StatsStore.revision >= 0 ? StatsStore.plays("zetamac") : ""
                }
            }
            LineChart {
                Layout.fillWidth: true
                implicitHeight: 120
                visible: page.hasZetamac
                series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores("zetamac", 30), color: Theme.accent }] : []
            }
        }

        ScoreSection {
            title: "80 in 8"
            entries: [{ key: "eighty", name: "Negative marking", color: Theme.accent },
                      { key: "eighty-nopenalty", name: "No penalty", color: Theme.blue }]
        }
        ScoreSection {
            title: "Number sequences"
            entries: [{ key: "sequences", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Quick estimates"
            entries: [{ key: "estimates", name: "", color: Theme.warning }]
            format: (v) => Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
            formatAverage: (v) => v.toFixed(1)
        }
        ScoreSection {
            title: "Probability & EV"
            entries: [{ key: "probability", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Stats sprint"
            entries: [{ key: "stats", name: "", color: Theme.blue }]
        }
        ScoreSection {
            title: "Market making (P&L)"
            entries: [{ key: "market", name: "", color: Theme.accent }]
            format: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(r % 1 === 0 ? 0 : 1) }
            formatAverage: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(1) }
        }
        ScoreSection {
            title: "Fermi markets"
            entries: [{ key: "fermi", name: "", color: Theme.blue }]
        }
        ScoreSection {
            title: "Order book"
            entries: [{ key: "orderbook", name: "", color: Theme.orange }]
        }
        ScoreSection {
            title: "ETF arbitrage (P&L)"
            entries: [{ key: "etf", name: "", color: Theme.blue }]
            format: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
            formatAverage: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
        }
        ScoreSection {
            title: "Options basics"
            entries: [{ key: "options", name: "", color: Theme.warning }]
        }
        ScoreSection {
            title: "Balloon Risk"
            entries: [{ key: "balloons-hidden", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Edge & Sizing (Kelly efficiency)"
            entries: [{ key: "betting", name: "", color: Theme.accent }]
            format: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v)) + "%"
            formatAverage: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v)) + "%"
        }
        ScoreSection {
            title: "Memory"
            entries: [{ key: "memory-grid", name: "Grid", color: Theme.accent },
                      { key: "memory-digits", name: "Digit span", color: Theme.blue }]
        }
        ScoreSection {
            title: "Pattern matrix"
            entries: [{ key: "matrix", name: "", color: Theme.orange }]
        }
        ScoreSection {
            title: "Split Focus"
            entries: [{ key: "multitask", name: "", color: Theme.blue }]
            format: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v))
            formatAverage: (v) => { const r = Math.round(v * 10) / 10; return (r < 0 ? "−" : "") + Math.abs(r).toFixed(1) }
        }

        SectionCard {
            title: "Question bank"
            RowLayout {
                spacing: 8
                StatTile { label: "Questions"; value: QuestionBank.totalCount }
                StatTile { label: "Solved"; value: QuestionBank.solvedCount; valueColor: Theme.accent }
                StatTile { label: "To review"; value: QuestionBank.reviewCount; valueColor: Theme.orange }
            }
            RowLayout {
                spacing: 8
                StatTile { label: "Starred"; value: QuestionBank.starredCount; valueColor: Theme.warning }
                StatTile { label: "Annotated"; value: QuestionBank.annotatedCount; valueColor: Theme.blue }
            }
            Repeater {
                model: QuestionBank.categories
                RowLayout {
                    Layout.fillWidth: true
                    readonly property var counts: {
                        // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
                        if (QuestionBank.revision < 0)
                            return ({})
                        return page.categoryCounts(modelData)
                    }
                    Label { Layout.fillWidth: true; text: modelData; elide: Text.ElideRight }
                    Label { text: counts.solved + " / " + counts.total; color: Theme.textMuted }
                    Rectangle {
                        Layout.preferredWidth: 80
                        implicitHeight: 6
                        radius: 3
                        color: Theme.surfaceHigh
                        Rectangle {
                            width: parent.width * (counts.total ? counts.solved / counts.total : 0)
                            height: parent.height
                            radius: 3
                            color: Theme.accent
                        }
                    }
                }
            }
        }

        AccentButton {
            variant: "tonal"
            text: "Back up, restore or reset in Settings"
            onClicked: page.StackView.view.push(Qt.resolvedUrl("SettingsPage.qml"))
        }
    }

    function categoryCounts(category) {
        return QuestionBank.categoryProgress(category)
    }
}
