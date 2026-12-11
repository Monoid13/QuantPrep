import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// A depth ladder for the Order Book questions: asks on top (the best next to the spread), bids below, each
// size drawn as a bar on its own side; then the orders that arrive and the trade tape, when a question has them.
// snapshot: { bids: [{ price, size }], asks: [...] (best first), tape: [{ price, size, side }], events, maxSize }
ColumnLayout {
    id: ladder
    property var snapshot: ({})
    // Levels shown on each side (questions never need more than three).
    property int levels: 4
    property int rowHeight: 24

    readonly property var askRows: snapshot && snapshot.asks ? snapshot.asks.slice(0, levels).reverse() : []
    readonly property var bidRows: snapshot && snapshot.bids ? snapshot.bids.slice(0, levels) : []
    readonly property int maxSize: snapshot && snapshot.maxSize ? snapshot.maxSize : 1
    readonly property var eventRows: snapshot && snapshot.events ? snapshot.events : []
    readonly property var tapeRows: snapshot && snapshot.tape ? snapshot.tape : []

    function lots(n) {
        return String(n).replace(/\B(?=(\d{3})+(?!\d))/g, ",")
    }

    spacing: 6

    component LevelRow: Rectangle {
        id: row
        required property var modelData
        required property int index
        property bool isBid: false
        property bool best: false
        readonly property real priceWidth: Math.min(96, width * 0.3)
        readonly property real sideWidth: (width - priceWidth) / 2

        Layout.fillWidth: true
        implicitHeight: ladder.rowHeight
        radius: 4
        color: best ? Theme.surfaceHigh : "transparent"

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            height: parent.height - 6
            width: Math.max(2, (row.sideWidth - 4) * row.modelData.size / ladder.maxSize)
            x: row.isBid ? row.sideWidth - width : row.sideWidth + row.priceWidth
            radius: 3
            color: row.isBid ? Theme.tint(Theme.accent, 0.25) : Theme.tint(Theme.danger, 0.25)
        }
        Label {
            x: row.isBid ? 0 : row.sideWidth + row.priceWidth
            width: row.sideWidth
            height: parent.height
            leftPadding: 8
            rightPadding: 8
            horizontalAlignment: row.isBid ? Text.AlignRight : Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            text: ladder.lots(row.modelData.size)
            color: row.isBid ? Theme.accent : Theme.danger
            font.pixelSize: Math.min(14, ladder.rowHeight * 0.6)
            font.bold: row.best
        }
        Label {
            x: row.sideWidth
            width: row.priceWidth
            height: parent.height
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: row.modelData.price
            color: Theme.text
            font.pixelSize: Math.min(15, ladder.rowHeight * 0.64)
            font.bold: true
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: book.implicitHeight + 8
        radius: Theme.radius
        color: Theme.surface
        border.color: Theme.border

        ColumnLayout {
            id: book
            anchors.fill: parent
            anchors.margins: 4
            spacing: 1

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                Layout.rightMargin: 8
                Label { Layout.fillWidth: true; text: "BID SIZE"; color: Theme.textMuted; font.pixelSize: 9; font.bold: true }
                Label { text: "PRICE"; color: Theme.textMuted; font.pixelSize: 9; font.bold: true }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: "ASK SIZE"
                    color: Theme.textMuted
                    font.pixelSize: 9
                    font.bold: true
                }
            }

            Repeater {
                model: ladder.askRows
                delegate: LevelRow {
                    best: index === ladder.askRows.length - 1
                }
            }

            // The gap between the best ask and the best bid (left unlabelled: some questions ask for it).
            Item {
                Layout.fillWidth: true
                implicitHeight: Math.max(8, ladder.rowHeight * 0.4)
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.4
                    height: 1
                    color: Theme.border
                }
            }

            Repeater {
                model: ladder.bidRows
                delegate: LevelRow {
                    isBid: true
                    best: index === 0
                }
            }
        }
    }

    // Orders that arrive, in turn.
    ColumnLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 4
        visible: ladder.eventRows.length > 0
        spacing: 2
        Repeater {
            model: ladder.eventRows
            Label {
                required property string modelData
                Layout.fillWidth: true
                text: modelData
                color: Theme.warning
                font.pixelSize: 13
                font.bold: true
                elide: Text.ElideRight
            }
        }
    }

    // The trade tape, oldest first.
    Flow {
        Layout.fillWidth: true
        visible: ladder.tapeRows.length > 0
        spacing: 4
        Repeater {
            model: ladder.tapeRows
            Rectangle {
                id: chip
                required property var modelData
                readonly property color sideColor: modelData.side === "B" ? Theme.accent : Theme.danger
                implicitWidth: chipLabel.implicitWidth + 12
                implicitHeight: 22
                radius: 6
                color: Theme.tint(sideColor, 0.15)
                Label {
                    id: chipLabel
                    anchors.centerIn: parent
                    text: chip.modelData.side + " " + ladder.lots(chip.modelData.size) + " @ " + chip.modelData.price
                    color: chip.sideColor
                    font.pixelSize: 11
                    font.bold: true
                }
            }
        }
    }
}
