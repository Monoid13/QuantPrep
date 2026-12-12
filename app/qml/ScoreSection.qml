import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Progress card for one game: best, recent average, plays and a chart, for each of its score keys.
// entries: [{ key, name, color }]; name may be empty when there is only one entry.
SectionCard {
    id: section
    property var entries: []
    // Formats a score for display (P&L games show a sign, others a plain number).
    property var format: (v) => v.toFixed(0)
    property var formatAverage: (v) => v.toFixed(1)

    readonly property bool hasAny: {
        // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
        if (StatsStore.revision < 0)
            return false
        for (const e of entries)
            if (StatsStore.hasScores(e.key))
                return true
        return false
    }

    Label {
        visible: !section.hasAny
        text: "Not played yet."
        color: Theme.textMuted
    }
    Repeater {
        model: section.entries
        ColumnLayout {
            required property var modelData
            readonly property bool has: StatsStore.revision >= 0 && StatsStore.hasScores(modelData.key)
            Layout.fillWidth: true
            visible: has
            spacing: 8
            Label { visible: modelData.name !== ""; text: modelData.name; font.bold: true }
            RowLayout {
                spacing: 8
                StatTile {
                    label: "Best"
                    valueColor: modelData.color
                    value: StatsStore.revision >= 0 ? section.format(StatsStore.best(modelData.key)) : ""
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: StatsStore.revision >= 0 ? section.formatAverage(StatsStore.average(modelData.key, 10)) : ""
                }
                StatTile {
                    label: "Played"
                    value: StatsStore.revision >= 0 ? StatsStore.plays(modelData.key) : ""
                }
            }
            LineChart {
                Layout.fillWidth: true
                implicitHeight: 100
                series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(modelData.key, 30), color: modelData.color }] : []
            }
        }
    }
}
