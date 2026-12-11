import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Hold'em Lab: play against bots with a coach, drills, a beginner's course and your stats.
Page {
    id: page
    title: "Hold'em Lab"
    background: Rectangle { color: Theme.background }

    readonly property var summary: PokerData.revision >= 0 ? PokerData.summary() : ({})

    function open(name, props) {
        page.StackView.view.push(Qt.resolvedUrl(name + ".qml"), props || {})
    }

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: "No-limit Texas Hold'em against bots that bluff, tilt and adapt to you. "
                  + "A coach grades every decision you make."
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }

        GameCard {
            title: "Play"
            tag: PokerData.settings.mode === "tournament" ? "TOURNAMENT" : "CASH"
            glyph: "♠"
            tint: Theme.accent
            subtitle: (PokerData.settings.numOpponents || 5) + " opponents · "
                      + (PokerData.settings.startingStackBB || 100) + " big blind stacks · coach "
                      + (PokerData.settings.coachMode === "off" ? "off" : "on")
            stat: page.summary.hands > 0
                  ? page.summary.hands + " hands · " + (page.summary.bb100 >= 0 ? "+" : "")
                    + page.summary.bb100.toFixed(1) + " bb/100"
                  : ""
            onClicked: page.open("PokerTablePage")
        }
        GameCard {
            title: "Drills"
            glyph: "⚑"
            tint: Theme.blue
            subtitle: "Preflop decisions, equity, pot odds, counting outs and reading showdowns."
            onClicked: page.open("PokerDrillsPage")
        }
        GameCard {
            title: "Learn"
            glyph: "♣"
            tint: Theme.warning
            subtitle: "A beginner's course: rules, hand rankings, positions, odds and strategy."
            onClicked: page.open("PokerLearnPage")
        }
        GameCard {
            title: "Opening ranges"
            glyph: "▦"
            tint: Theme.accent
            subtitle: "Which hands to open from each seat: the charts the bots and the coach use."
            onClicked: page.open("PokerRangesPage")
        }
        GameCard {
            title: "Stats & hand history"
            glyph: "↗"
            tint: Theme.orange
            subtitle: "Win rate, coach grades, your leaks, results by position and every hand replayed."
            onClicked: page.open("PokerStatsPage")
        }
        GameCard {
            title: "Settings"
            glyph: "⚙"
            tint: Theme.textMuted
            subtitle: "Opponents, cash or tournament, speed, coach and beginner help."
            onClicked: page.open("PokerSettingsPage")
        }
    }
}
