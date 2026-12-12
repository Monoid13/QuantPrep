import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Poker settings"
    background: PageBackground {}

    readonly property var s: PokerData.settings
    readonly property var lineups: PokerData.lineups()

    function set(key, value) { PokerData.setSetting(key, value) }

    component Toggle: Switch {
        property string key: ""
        Layout.fillWidth: true
        checked: page.s[key] === true
        onToggled: page.set(key, checked)
    }

    component Choice: ComboBox {
        property string key: ""
        property var values: []
        property var labels: []
        Layout.fillWidth: true
        model: labels
        currentIndex: Math.max(0, values.indexOf(page.s[key]))
        onActivated: (index) => page.set(key, values[index])
    }

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: "Table changes (opponents, stacks, mode) apply from the next new game."
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }

        SectionCard {
            title: "Game"
            Label { text: "Format"; color: Theme.textMuted }
            Choice { key: "mode"; values: ["cash", "tournament"]; labels: ["Cash game", "Tournament (rising blinds)"] }
            Label { text: "Opponents"; color: Theme.textMuted }
            RowLayout {
                Layout.fillWidth: true
                Slider {
                    Layout.fillWidth: true
                    from: 1
                    to: 8
                    stepSize: 1
                    snapMode: Slider.SnapAlways
                    value: page.s.numOpponents || 5
                    onMoved: page.set("numOpponents", Math.round(value))
                }
                Label { text: page.s.numOpponents || 5; font.bold: true; Layout.preferredWidth: 20 }
            }
            Label { text: "Opponent line-up"; color: Theme.textMuted }
            Choice {
                key: "lineup"
                values: page.lineups.map(l => l.key)
                labels: page.lineups.map(l => l.label)
            }
            Label {
                Layout.fillWidth: true
                text: ((page.lineups.find(l => l.key === page.s.lineup) || {}).seats || []).join(", ")
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Label { text: "Starting stack"; color: Theme.textMuted }
            Choice { key: "startingStackBB"; values: [20, 40, 100, 200]; labels: ["20 big blinds", "40 big blinds", "100 big blinds", "200 big blinds"] }
            Toggle { key: "autoRebuy"; text: "Rebuy automatically when broke (cash)" }
            Toggle { key: "autoDeal"; text: "Deal the next hand automatically" }
            Label { text: "Speed"; color: Theme.textMuted }
            Choice { key: "speed"; values: ["relaxed", "normal", "fast"]; labels: ["Relaxed", "Normal", "Fast"] }
        }

        SectionCard {
            title: "Coach"
            Label { text: "Grade my decisions"; color: Theme.textMuted }
            Choice { key: "coachMode"; values: ["all", "mistakes", "off"]; labels: ["Every decision", "Only mistakes", "Off"] }
            Toggle { key: "beginnerMode"; text: "Beginner help (plain language)" }
            Toggle { key: "showSuggestion"; text: "Show the suggested move" }
            Toggle { key: "allInEquity"; text: "Show equity when players are all-in" }
        }

        SectionCard {
            title: "Table"
            Toggle { key: "showHud"; text: "Show opponent stats (VPIP / PFR / AF)" }
            Toggle { key: "revealProfiles"; text: "Show each bot's playing style" }
            Toggle { key: "showAllCards"; text: "Show everyone's cards (practice mode)" }
            Toggle { key: "fourColor"; text: "Four-colour deck" }
            Toggle { key: "revealInReview"; text: "Show all cards in hand history" }
            Label { text: "Your name"; color: Theme.textMuted }
            TextField {
                Layout.fillWidth: true
                text: page.s.heroName || ""
                maximumLength: 16
                onEditingFinished: page.set("heroName", text)
            }
        }
    }
}
