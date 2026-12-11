import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Poker drills"
    background: Rectangle { color: Theme.background }

    readonly property var stats: PokerData.revision >= 0 ? PokerData.summary().drills : ({})
    readonly property var glyphs: ({ preflop: "A♠", equity: "%", potodds: "÷", outs: "#", showdown: "♛" })

    PageColumn {
        anchors.fill: parent
        Repeater {
            model: PokerData.drills()
            GameCard {
                readonly property var s: (page.stats || []).find(d => d.key === modelData.key) || ({})
                title: modelData.title
                glyph: page.glyphs[modelData.key] || "?"
                tint: Theme.blue
                subtitle: modelData.desc
                stat: s.attempts > 0 ? s.correct + " / " + s.attempts + " correct · best streak " + s.bestStreak : ""
                onClicked: page.StackView.view.push(Qt.resolvedUrl("PokerDrillPage.qml"),
                                                    { kind: modelData.key, title: modelData.title })
            }
        }
    }
}
