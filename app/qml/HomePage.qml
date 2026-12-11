import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "QuantPrep"
    background: Rectangle { color: Theme.background }

    function open(name) {
        page.StackView.view.push(Qt.resolvedUrl(name + ".qml"))
    }

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: "Speed arithmetic, poker, risk-taking and interview questions for quant trading prep."
            color: Theme.textMuted
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        Label {
            Layout.topMargin: 8
            text: "PRACTICE"
            color: Theme.textMuted
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 1.2
        }

        GameCard {
            title: "Zetamac Arithmetic"
            tag: "SPEED"
            glyph: "±"
            tint: Theme.accent
            subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer."
            stat: {
                StatsStore.revision
                return StatsStore.hasScores("zetamac")
                       ? "Best: " + StatsStore.best("zetamac").toFixed(0) + "  ·  Avg (last 10): "
                         + StatsStore.average("zetamac", 10).toFixed(1)
                       : ""
            }
            onClicked: page.open("ZetamacPage")
        }

        GameCard {
            title: "80 in 8"
            tag: "TEST"
            glyph: "80"
            tint: Theme.orange
            subtitle: "80 hard mental-maths questions in 8 minutes: decimals, fractions, percentages, "
                      + "multi-step sums. A new random paper every time."
            stat: {
                StatsStore.revision
                return StatsStore.hasScores("eighty")
                       ? "Best: " + StatsStore.best("eighty").toFixed(0) + " / 80  ·  Avg (last 10): "
                         + StatsStore.average("eighty", 10).toFixed(1)
                       : ""
            }
            onClicked: page.open("EightyPage")
        }

        GameCard {
            title: "Hold'em Lab"
            tag: "POKER"
            glyph: "♠"
            tint: Theme.blue
            subtitle: "No-limit Texas Hold'em against bots, with a coach that grades every decision. "
                      + "Plus drills, a beginner's course and hand history."
            stat: {
                PokerData.revision
                const s = PokerData.summary()
                return s.hands > 0 ? s.hands + " hands played · " + (s.bb100 >= 0 ? "+" : "") + s.bb100.toFixed(1) + " bb/100" : ""
            }
            onClicked: page.open("PokerHomePage")
        }

        GameCard {
            title: "Balloon Risk"
            tag: "RISK"
            glyph: "◉"
            tint: Theme.danger
            subtitle: "Pump ten balloons for points and bank before they pop. "
                      + "Four colours, each with its own pop chance."
            stat: {
                StatsStore.revision
                const parts = []
                if (StatsStore.hasScores("balloons"))
                    parts.push("Best: " + StatsStore.best("balloons").toFixed(0))
                if (StatsStore.hasScores("balloons-hidden"))
                    parts.push("Hidden odds: " + StatsStore.best("balloons-hidden").toFixed(0))
                return parts.join("  ·  ")
            }
            onClicked: page.open("BalloonPage")
        }

        Label {
            Layout.topMargin: 8
            text: "STUDY"
            color: Theme.textMuted
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 1.2
        }

        GameCard {
            title: "Question Bank"
            glyph: "?"
            tint: Theme.warning
            subtitle: QuestionBank.totalCount === 0
                      ? "Empty. Add your own brainteasers, probability and interview questions."
                      : QuestionBank.totalCount + (QuestionBank.totalCount === 1 ? " question" : " questions")
                        + ". Highlight, take notes, star favourites."
            stat: QuestionBank.totalCount === 0 ? ""
                  : QuestionBank.solvedCount + " solved  ·  " + QuestionBank.reviewCount + " to review  ·  "
                    + QuestionBank.starredCount + " starred"
            onClicked: page.open("QuestionBankPage")
        }
        GameCard {
            title: "Progress"
            glyph: "↗"
            tint: Theme.blue
            subtitle: "Zetamac, 80 in 8 and Balloon Risk personal bests, averages and score history, plus question-bank progress."
            onClicked: page.open("StatsPage")
        }
    }
}
