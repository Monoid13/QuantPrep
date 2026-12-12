import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The top of every game's set-up screen: the game's icon (as on the Home tile), what it is about, then the
// best, average and games-played tiles once there are scores.
ColumnLayout {
    id: gameHeader
    property string gameKey: ""
    // StatsStore key for the tiles; empty hides them.
    property string statsKey: ""
    property string headline: ""
    property string description: ""
    property var format: v => v.toFixed(0)
    property var formatAverage: v => v.toFixed(1)

    readonly property var game: GameCatalog.find(gameKey)
    // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition. The tiles read it
    // too: hasScores stays true after another game, so it alone would not refresh them.
    readonly property bool hasScores: statsKey !== "" && StatsStore.revision >= 0 && StatsStore.hasScores(statsKey)

    Layout.fillWidth: true
    spacing: 12

    // The game's icon and blurb on a faint wash of its colour, fading out to the right.
    Rectangle {
        id: band
        readonly property color wash: gameHeader.game ? gameHeader.game.tint : Theme.accent
        Layout.fillWidth: true
        implicitHeight: intro.implicitHeight + 28
        radius: Theme.radiusLarge
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Theme.tint(band.wash, 0.12) }
            GradientStop { position: 1; color: Theme.tint(band.wash, 0.02) }
        }

        RowLayout {
            id: intro
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            spacing: 14

            AppIcon {
                Layout.alignment: Qt.AlignTop
                size: 52
                glyph: gameHeader.game ? gameHeader.game.glyph : ""
                tint: gameHeader.game ? gameHeader.game.tint : Theme.accent
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 4
                Label {
                    Layout.fillWidth: true
                    visible: gameHeader.headline !== ""
                    text: gameHeader.headline
                    color: Theme.text
                    font.pixelSize: Theme.fontHeadline
                    font.bold: true
                    font.letterSpacing: Theme.headingSpacing
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: gameHeader.description !== ""
                    text: gameHeader.description
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: gameHeader.hasScores
        spacing: 8
        StatTile {
            label: "Best"
            value: StatsStore.revision >= 0 && gameHeader.hasScores ? gameHeader.format(StatsStore.best(gameHeader.statsKey)) : ""
            valueColor: gameHeader.game ? gameHeader.game.tint : Theme.accent
        }
        StatTile {
            label: "Avg (last 10)"
            value: StatsStore.revision >= 0 && gameHeader.hasScores ? gameHeader.formatAverage(StatsStore.average(gameHeader.statsKey, 10)) : ""
        }
        StatTile {
            label: "Played"
            value: StatsStore.revision >= 0 && gameHeader.hasScores ? String(StatsStore.plays(gameHeader.statsKey)) : ""
        }
    }

    Label {
        Layout.fillWidth: true
        visible: gameHeader.statsKey !== "" && !gameHeader.hasScores
        text: "No scores yet. Your best, average and games played will show here."
        color: Theme.textMuted
        font.pixelSize: Theme.fontBodySmall
        wrapMode: Text.WordWrap
    }
}
