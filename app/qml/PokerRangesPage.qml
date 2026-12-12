import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Opening (raise-first-in) charts by position, 6-max at 100 big blinds: the same charts the bots
// and the coach use. Pairs run down the diagonal, suited hands above it and offsuit hands below.
Page {
    id: page
    title: "Opening ranges"
    background: PageBackground {}

    property string position: ""
    readonly property var chart: PokerData.rangeChart(position)

    PageColumn {
        anchors.fill: parent

        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: page.chart.positions || []
                Rectangle {
                    width: posLabel.implicitWidth + 22
                    height: 32
                    radius: 16
                    readonly property bool on: modelData === page.chart.position
                    color: on ? Theme.tint(Theme.accent, 0.25) : Theme.surfaceHigh
                    border.color: on ? Theme.accent : Theme.border
                    Label {
                        id: posLabel
                        anchors.centerIn: parent
                        text: modelData === "HU" ? "Heads-up" : modelData
                        font.bold: true
                        font.pixelSize: 13
                    }
                    MouseArea { anchors.fill: parent; onClicked: page.position = modelData }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: "Open-raise " + Math.round((page.chart.width || 0) * 100) + "% of hands from "
                  + (page.chart.position === "HU" ? "the button heads-up" : page.chart.position) + " when everyone before you folded."
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }

        Grid {
            id: grid
            Layout.fillWidth: true
            Layout.preferredHeight: width
            columns: 13
            spacing: 2
            readonly property real cell: (width - 12 * spacing) / 13
            Repeater {
                model: page.chart.cells || []
                Rectangle {
                    width: grid.cell
                    height: grid.cell
                    radius: 3
                    color: modelData.open
                           ? (modelData.type === "pair" ? "#2FBF7F" : modelData.type === "suited" ? "#3DDC97" : "#8FD9B6")
                           : Theme.surface
                    border.color: Theme.border
                    border.width: modelData.open ? 0 : 1
                    Label {
                        anchors.centerIn: parent
                        text: modelData.name
                        color: modelData.open ? "#06140D" : Theme.textMuted
                        font.pixelSize: Math.max(7, grid.cell * 0.3)
                        font.bold: modelData.open
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            text: "Diagonal: pairs. Above: suited (s). Below: offsuit (o)."
            color: Theme.textMuted
            font.pixelSize: 12
        }

        SectionCard {
            title: "In range notation"
            Label {
                Layout.fillWidth: true
                text: page.chart.text || ""
                wrapMode: Text.WordWrap
                font.family: "monospace"
                font.pixelSize: 12
            }
        }
    }
}
