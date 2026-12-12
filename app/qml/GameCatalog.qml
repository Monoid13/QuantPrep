pragma Singleton
import QtQuick

// Every game and destination on the Practice tab, in launcher order. `section` is empty for the two at the top
// (they still show up in a search). `statsKeys` are the StatsStore keys a game records its scores under.
QtObject {
    readonly property var games: [
        { key: "daily", name: "Daily Workout", glyph: "☀", tint: Theme.accent, section: "", tag: "DAILY",
          page: "DailyPage", keywords: "streak today",
          statsKeys: ["daily"],
          subtitle: "Today's 30 questions: arithmetic, 80 in 8, sequences, probability, options, order book and "
                    + "Fermi. Same set for everyone, new each day." },
        { key: "review", name: "Review Mistakes", glyph: "↺", tint: Theme.warning, section: "", tag: "REVIEW",
          page: "ReviewPage", keywords: "deck leitner wrong",
          statsKeys: [],
          subtitle: "Wrong answers come back after 1, 3 and 7 days until you've got them right three times." },
        { key: "zetamac", name: "Zetamac Arithmetic", glyph: "±", tint: Theme.accent, section: "MENTAL MATHS",
          tag: "SPEED", page: "ZetamacPage", keywords: "arithmetic speed drill",
          statsKeys: ["zetamac"],
          subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer." },
        { key: "eighty", name: "80 in 8", glyph: "80", tint: Theme.orange, section: "MENTAL MATHS", tag: "TEST",
          page: "EightyPage", keywords: "eighty mental maths decimals fractions percentages",
          statsKeys: ["eighty", "eighty-nopenalty"],
          subtitle: "80 multiple-choice mental-maths questions in 8 minutes: decimals, fractions, "
                    + "percentages, multi-step sums. A new random paper every time." },
        { key: "sequences", name: "Number Sequences", glyph: "1 2 ?", tint: Theme.blue, section: "MENTAL MATHS",
          tag: "TEST", page: "QuizPage", props: { kind: "sequences" }, keywords: "next term puzzle",
          statsKeys: ["sequences"],
          subtitle: "20 next-term puzzles in 10 minutes: second differences, interleaving, recurrences." },
        { key: "estimates", name: "Quick Estimates", glyph: "≈×", tint: Theme.warning, section: "MENTAL MATHS",
          tag: "ESTIMATE", page: "EstimatePage", keywords: "approximate rounding products ratios percent tolerance",
          statsKeys: ["estimates"],
          subtitle: "Three minutes of rough maths: products, quotients, percentages, roots and growth. "
                    + "Within 5% scores a point." },
        { key: "probability", name: "Probability & EV", glyph: "%", tint: Theme.warning,
          section: "PROBABILITY & RISK", tag: "ESTIMATE", page: "QuizPage", props: { kind: "probability" },
          keywords: "expected value odds",
          statsKeys: ["probability"],
          subtitle: "Probability and expected-value questions: half need the exact answer, half a good estimate." },
        { key: "stats", name: "Stats Sprint", glyph: "σ", tint: Theme.blue, section: "PROBABILITY & RISK",
          tag: "STATS", page: "StatsSprintPage",
          keywords: "statistics mean variance correlation regression normal confidence sharpe",
          statsKeys: ["stats"],
          subtitle: "20 statistics questions in 10 minutes: variance, correlation, regression, the normal curve, "
                    + "confidence intervals and annualising volatility." },
        { key: "balloons", name: "Balloon Risk", glyph: "◉", tint: Theme.danger, section: "PROBABILITY & RISK",
          tag: "RISK", page: "BalloonPage", keywords: "pump pop bank",
          statsKeys: ["balloons-hidden"],
          subtitle: "Pump ten balloons for points and bank before they pop. "
                    + "Four colours, each with its own secret pop chance." },
        { key: "betting", name: "Edge & Sizing", glyph: "f*", tint: Theme.accent, section: "PROBABILITY & RISK",
          tag: "SIZING", page: "BettingPage", keywords: "kelly bankroll gamble bet",
          statsKeys: ["betting"],
          subtitle: "20 gambles and a $1,000 bankroll. Work out the odds, spot the bad bets and size the "
                    + "good ones. Scored against the Kelly criterion." },
        { key: "market", name: "Market Making", glyph: "⇅", tint: Theme.accent, section: "TRADING",
          tag: "INTERVIEW", page: "MarketPage", keywords: "bid ask spread dice cards quote",
          statsKeys: ["market"],
          subtitle: "Quote a bid and ask on a hidden sum of dice, cards, coins or numbered balls as it is revealed. "
                    + "A sharp trader picks you off; customers pay your spread." },
        { key: "fermi", name: "Fermi Markets", glyph: "10ⁿ", tint: Theme.blue, section: "TRADING",
          tag: "ESTIMATE", page: "FermiPage", keywords: "estimate range order of magnitude",
          statsKeys: ["fermi"],
          subtitle: "Make a market on ten unknowns, from 2³⁷ to the distance to the Moon. Quote an honest 80% "
                    + "range: tight and right scores best." },
        { key: "orderbook", name: "Order Book", glyph: "▤", tint: Theme.orange, section: "TRADING", tag: "BOOK",
          page: "OrderBookPage", keywords: "depth ladder tape microprice queue",
          statsKeys: ["orderbook"],
          subtitle: "20 questions on reading a depth ladder and trade tape: spread, mid, microprice, sweep prices, "
                    + "queue position and the book after each order." },
        { key: "etf", name: "ETF Arbitrage", glyph: "≈", tint: Theme.blue, section: "TRADING", tag: "SIMULATION",
          page: "EtfPage", keywords: "arb hedge delta stocks",
          statsKeys: ["etf"],
          subtitle: "Two minutes of live quotes. Trade the ETF against its three stocks when it lags, "
                    + "and keep your delta hedged." },
        { key: "options", name: "Options Basics", glyph: "Δ", tint: Theme.warning, section: "TRADING",
          tag: "OPTIONS", page: "OptionsPage", keywords: "greeks delta put call parity straddle",
          statsKeys: ["options"],
          subtitle: "20 options questions in 10 minutes: payoffs, put-call parity, spreads, straddles, "
                    + "delta hedging and the Greeks. Starts easy, gets harder." },
        { key: "poker", name: "Hold'em Lab", glyph: "♠", tint: Theme.blue, section: "TRADING", tag: "POKER",
          page: "PokerHomePage", keywords: "poker holdem texas cards bots coach",
          statsKeys: [],
          subtitle: "No-limit Texas Hold'em against bots, with a coach that grades every decision. "
                    + "Plus drills, a beginner's course and hand history." },
        { key: "memory", name: "Memory", glyph: "▦", tint: Theme.orange, section: "GAMES", tag: "ASSESSMENT",
          page: "MemoryPage", keywords: "grid digits",
          statsKeys: ["memory-grid", "memory-digits"],
          subtitle: "Remember lit squares on a grid, or a growing string of digits. Three lives." },
        { key: "multitask", name: "Split Focus", glyph: "A|B", tint: Theme.blue, section: "GAMES",
          tag: "ASSESSMENT", page: "MultitaskPage", keywords: "multitask multitasking gauges letters",
          statsKeys: ["multitask"],
          subtitle: "Three minutes of multitasking: check equations while keeping drifting gauges in their "
                    + "bands, then catch the target letter too." },
        { key: "matrix", name: "Pattern Matrix", glyph: "▲●", tint: Theme.orange, section: "GAMES",
          tag: "ASSESSMENT", page: "MatrixPage", keywords: "abstract reasoning logic shapes puzzle inductive",
          statsKeys: ["matrix"],
          subtitle: "15 picture puzzles in 10 minutes: find the rule in a 3 × 3 grid of shapes and pick the "
                    + "missing one." }
    ]

    function find(key) {
        return games.find(g => g.key === key)
    }
}
