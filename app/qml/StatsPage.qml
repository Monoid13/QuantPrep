import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Progress"
    background: Rectangle { color: Theme.background }

    readonly property bool hasZetamac: { StatsStore.revision; return StatsStore.hasScores("zetamac") }

    Dialog {
        id: confirmReset
        anchors.centerIn: parent

        modal: true
        title: "Reset statistics?"
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: {
            StatsStore.clear()
            QuestionBank.resetProgress()
            close()
        }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "All game scores and solved / review marks will be erased. "
                  + "Stars, notes and highlights are kept."
        }
    }

    PageColumn {
        anchors.fill: parent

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
                    value: { StatsStore.revision; return StatsStore.best("zetamac").toFixed(0) }
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: { StatsStore.revision; return StatsStore.average("zetamac", 10).toFixed(1) }
                }
                StatTile {
                    label: "Played"
                    value: { StatsStore.revision; return StatsStore.plays("zetamac") }
                }
            }
            LineChart {
                Layout.fillWidth: true
                implicitHeight: 120
                visible: page.hasZetamac
                series: { StatsStore.revision; return [{ values: StatsStore.recentScores("zetamac", 30), color: Theme.accent }] }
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
            title: "Probability & EV"
            entries: [{ key: "probability", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Market making (P&L)"
            entries: [{ key: "market", name: "", color: Theme.accent }]
            format: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(r % 1 === 0 ? 0 : 1) }
            formatAverage: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(1) }
        }
        ScoreSection {
            title: "ETF arbitrage (P&L)"
            entries: [{ key: "etf", name: "", color: Theme.blue }]
            format: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
            formatAverage: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
        }
        ScoreSection {
            title: "Balloon Risk"
            entries: [{ key: "balloons-hidden", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Memory"
            entries: [{ key: "memory-grid", name: "Grid", color: Theme.accent },
                      { key: "memory-digits", name: "Digit span", color: Theme.blue }]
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
                        QuestionBank.revision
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
            outlined: true
            text: "Reset statistics"
            onClicked: confirmReset.open()
        }
    }

    function categoryCounts(category) {
        return QuestionBank.categoryProgress(category)
    }
}
