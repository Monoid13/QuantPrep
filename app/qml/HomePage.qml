import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "QuantPrep"
    background: Rectangle { color: Theme.background }

    component SectionLabel: Label {
        Layout.topMargin: 8
        color: Theme.textMuted
        font.pixelSize: 12
        font.bold: true
        font.letterSpacing: 1.2
    }

    function open(name) {
        page.StackView.view.push(Qt.resolvedUrl(name + ".qml"))
    }

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: "Mental maths, probability, trading games and interview questions for quant trading prep."
            color: Theme.textMuted
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        SectionLabel { text: "TODAY" }

        GameCard {
            title: "Daily Workout"
            tag: StatsStore.revision >= 0 && StatsStore.dailySummary(StatsStore.today).doneToday ? "DONE" : "DAILY"
            glyph: "☀"
            tint: Theme.accent
            subtitle: "Today's 30 questions: arithmetic, 80 in 8, sequences, probability, options, order book and "
                      + "Fermi. Same set for everyone, new each day."
            stat: {
                // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
                if (StatsStore.revision < 0)
                    return ""
                const d = StatsStore.dailySummary(StatsStore.today)
                if (d.days === 0)
                    return ""
                const days = d.streak + (d.streak === 1 ? " day" : " days")
                if (d.doneToday)
                    return "Streak " + days + "  ·  Today " + (Number.isInteger(d.todayScore) ? d.todayScore.toFixed(0)
                                                                                          : d.todayScore.toFixed(1)) + " / 30"
                return d.streak > 0 ? "Streak " + days + ": do today's to keep it" : "Last streak over: start a new one"
            }
            onClicked: page.open("DailyPage")
        }

        GameCard {
            title: "Review Mistakes"
            tag: {
                if (MistakeDeck.revision < 0)
                    return ""
                const n = MistakeDeck.dueCount(StatsStore.today)
                return n > 0 ? n + " DUE" : ""
            }
            glyph: "↺"
            tint: Theme.warning
            subtitle: "Wrong answers come back after 1, 3 and 7 days until you've got them right three times."
            stat: {
                if (MistakeDeck.revision < 0)
                    return ""
                const s = MistakeDeck.summary(StatsStore.today)
                return s.total > 0 ? s.active + " in deck  ·  " + s.retired + " mastered" : ""
            }
            onClicked: page.open("ReviewPage")
        }

        SectionLabel { text: "MENTAL MATHS" }

        GameCard {
            title: "Zetamac Arithmetic"
            tag: "SPEED"
            glyph: "±"
            tint: Theme.accent
            subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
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
            subtitle: "80 multiple-choice mental-maths questions in 8 minutes: decimals, fractions, "
                      + "percentages, multi-step sums. A new random paper every time."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("eighty")
                       ? "Best: " + StatsStore.best("eighty").toFixed(0) + " / 80  ·  Avg (last 10): "
                         + StatsStore.average("eighty", 10).toFixed(1)
                       : ""
            }
            onClicked: page.open("EightyPage")
        }

        GameCard {
            title: "Number Sequences"
            tag: "TEST"
            glyph: "1 2 ?"
            tint: Theme.blue
            subtitle: "20 next-term puzzles in 10 minutes: second differences, interleaving, recurrences."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("sequences") ? "Best: " + StatsStore.best("sequences").toFixed(0) + " / 20" : ""
            }
            onClicked: page.StackView.view.push(Qt.resolvedUrl("QuizPage.qml"), { kind: "sequences" })
        }

        SectionLabel { text: "PROBABILITY & RISK" }

        GameCard {
            title: "Probability & EV"
            tag: "ESTIMATE"
            glyph: "%"
            tint: Theme.warning
            subtitle: "Probability and expected-value questions: half need the exact answer, half a good estimate."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("probability") ? "Best: " + StatsStore.best("probability").toFixed(0) + " / 24" : ""
            }
            onClicked: page.StackView.view.push(Qt.resolvedUrl("QuizPage.qml"), { kind: "probability" })
        }

        GameCard {
            title: "Balloon Risk"
            tag: "RISK"
            glyph: "◉"
            tint: Theme.danger
            subtitle: "Pump ten balloons for points and bank before they pop. "
                      + "Four colours, each with its own secret pop chance."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("balloons-hidden")
                       ? "Best: " + StatsStore.best("balloons-hidden").toFixed(0) : ""
            }
            onClicked: page.open("BalloonPage")
        }

        GameCard {
            title: "Edge & Sizing"
            tag: "SIZING"
            glyph: "f*"
            tint: Theme.accent
            subtitle: "20 gambles and a $1,000 bankroll. Work out the odds, spot the bad bets and size the "
                      + "good ones. Scored against the Kelly criterion."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                if (!StatsStore.hasScores("betting"))
                    return ""
                const b = Math.round(StatsStore.best("betting"))
                return "Best: " + (b < 0 ? "−" : "") + Math.abs(b) + "% Kelly"
            }
            onClicked: page.open("BettingPage")
        }

        SectionLabel { text: "TRADING" }

        GameCard {
            title: "Market Making"
            tag: "INTERVIEW"
            glyph: "⇅"
            tint: Theme.accent
            subtitle: "Quote a bid and ask on a hidden sum of dice or cards as it is revealed. "
                      + "A sharp trader picks you off; customers pay your spread."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                if (!StatsStore.hasScores("market"))
                    return ""
                const b = StatsStore.best("market"), a = StatsStore.average("market", 10)
                return "Best P&L: " + (b >= 0 ? "+" : "") + b.toFixed(1) + "  ·  Avg: " + (a >= 0 ? "+" : "") + a.toFixed(1)
            }
            onClicked: page.open("MarketPage")
        }

        GameCard {
            title: "Fermi Markets"
            tag: "ESTIMATE"
            glyph: "10ⁿ"
            tint: Theme.blue
            subtitle: "Make a market on ten unknowns, from 2³⁷ to the distance to the Moon. Quote an honest 80% "
                      + "range: tight and right scores best."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("fermi")
                       ? "Best: " + StatsStore.best("fermi").toFixed(0) + " / 1000  ·  Avg (last 10): "
                         + StatsStore.average("fermi", 10).toFixed(0)
                       : ""
            }
            onClicked: page.open("FermiPage")
        }

        GameCard {
            title: "Order Book"
            tag: "BOOK"
            glyph: "▤"
            tint: Theme.orange
            subtitle: "20 questions on reading a depth ladder and trade tape: spread, mid, microprice, sweep prices, "
                      + "queue position and the book after each order."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("orderbook") ? "Best: " + StatsStore.best("orderbook").toFixed(0) + " / 20" : ""
            }
            onClicked: page.open("OrderBookPage")
        }

        GameCard {
            title: "ETF Arbitrage"
            tag: "SIMULATION"
            glyph: "≈"
            tint: Theme.blue
            subtitle: "Two minutes of live quotes. Trade the ETF against its three stocks when it lags, "
                      + "and keep your delta hedged."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("etf") ? "Best P&L: $" + StatsStore.best("etf").toFixed(0) : ""
            }
            onClicked: page.open("EtfPage")
        }

        GameCard {
            title: "Options Basics"
            tag: "OPTIONS"
            glyph: "Δ"
            tint: Theme.warning
            subtitle: "20 options questions in 10 minutes: payoffs, put-call parity, spreads, straddles, "
                      + "delta hedging and the Greeks. Starts easy, gets harder."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                return StatsStore.hasScores("options") ? "Best: " + StatsStore.best("options").toFixed(0) + " / 20" : ""
            }
            onClicked: page.open("OptionsPage")
        }

        GameCard {
            title: "Hold'em Lab"
            tag: "POKER"
            glyph: "♠"
            tint: Theme.blue
            subtitle: "No-limit Texas Hold'em against bots, with a coach that grades every decision. "
                      + "Plus drills, a beginner's course and hand history."
            stat: {
                if (PokerData.revision < 0)
                    return ""
                const s = PokerData.summary()
                return s.hands > 0 ? s.hands + " hands played · " + (s.bb100 >= 0 ? "+" : "") + s.bb100.toFixed(1) + " bb/100" : ""
            }
            onClicked: page.open("PokerHomePage")
        }

        SectionLabel { text: "GAMES" }

        GameCard {
            title: "Memory"
            tag: "ASSESSMENT"
            glyph: "▦"
            tint: Theme.orange
            subtitle: "Remember lit squares on a grid, or a growing string of digits. Three lives."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                const parts = []
                if (StatsStore.hasScores("memory-grid"))
                    parts.push("Grid best: " + StatsStore.best("memory-grid").toFixed(0))
                if (StatsStore.hasScores("memory-digits"))
                    parts.push("Digits best: " + StatsStore.best("memory-digits").toFixed(0))
                return parts.join("  ·  ")
            }
            onClicked: page.open("MemoryPage")
        }

        GameCard {
            title: "Split Focus"
            tag: "ASSESSMENT"
            glyph: "A|B"
            tint: Theme.blue
            subtitle: "Three minutes of multitasking: check equations while keeping drifting gauges in their "
                      + "bands, then catch the target letter too."
            stat: {
                if (StatsStore.revision < 0)
                    return ""
                if (!StatsStore.hasScores("multitask"))
                    return ""
                const b = Math.round(StatsStore.best("multitask"))
                return "Best: " + (b < 0 ? "−" : "") + Math.abs(b)
            }
            onClicked: page.open("MultitaskPage")
        }

        SectionLabel { text: "STUDY" }

        GameCard {
            title: "Question Bank"
            glyph: "?"
            tint: Theme.warning
            subtitle: QuestionBank.totalCount === 0
                      ? "Empty. Add your own brainteasers, probability and interview questions."
                      : QuestionBank.totalCount + (QuestionBank.totalCount === 1 ? " question" : " questions")
                        + ". Highlight, take notes and photos, star favourites."
            stat: QuestionBank.totalCount === 0 ? ""
                  : QuestionBank.solvedCount + " solved  ·  " + QuestionBank.reviewCount + " to review  ·  "
                    + QuestionBank.starredCount + " starred"
            onClicked: page.open("QuestionBankPage")
        }
        GameCard {
            title: "Progress"
            glyph: "↗"
            tint: Theme.blue
            subtitle: "Personal bests, averages and score history for every game, question-bank progress, "
                      + "and backing up or restoring all your data."
            onClicked: page.open("StatsPage")
        }
    }
}
