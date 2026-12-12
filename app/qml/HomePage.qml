import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QuantPrep

// The Practice tab: today's workout and review at the top, then every game as an app icon in a launcher grid.
// Touch and hold an icon for its description and best score.
Page {
    id: page
    title: "QuantPrep"
    background: Rectangle { color: Theme.background }

    property string query: ""

    readonly property real columnWidth: Math.min(width - Theme.gutter * 2, Theme.maxContentWidth)
    // Four icons across a phone (cells of 72 px or more), more on wider screens.
    readonly property int columns: Math.max(4, Math.floor(columnWidth / 96))
    readonly property real cellWidth: Math.floor(columnWidth / columns)
    readonly property bool wide: columnWidth >= 560
    // Short screens (phones in landscape): the search field folds into a header button and the Today cards
    // shrink to one row, so the first row of icons still shows without scrolling.
    readonly property bool compact: height > 0 && height < 420
    property bool searchOpen: false
    readonly property bool showSearch: !compact || searchOpen || query !== ""
    // The Review card stacks its icon over its text when it sits beside a full-height Daily Workout card.
    readonly property bool stackedReview: wide && !compact

    property Component headerActions: ToolButton {
        visible: !page.showSearch
        Accessible.name: "Search games"
        onClicked: page.openSearch()
        // A magnifying glass.
        contentItem: Item {
            implicitWidth: 24
            implicitHeight: 24
            Rectangle {
                x: 3
                y: 3
                width: 13
                height: 13
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: Theme.text
            }
            Rectangle {
                x: 13
                y: 16
                width: 8
                height: 2.5
                radius: 1
                rotation: 45
                color: Theme.text
            }
        }
    }

    readonly property var daily: StatsStore.revision >= 0 ? StatsStore.dailySummary(StatsStore.today) : ({})
    readonly property int dueCount: MistakeDeck.revision >= 0 ? MistakeDeck.dueCount(StatsStore.today) : 0
    readonly property var deck: MistakeDeck.revision >= 0 ? MistakeDeck.summary(StatsStore.today) : ({})

    readonly property var sectionNames: ["MENTAL MATHS", "PROBABILITY & RISK", "TRADING", "GAMES"]

    // Every destination on this tab. `section` is empty for the two at the top (they still show up in a search).
    readonly property var games: [
        { key: "daily", name: "Daily Workout", glyph: "☀", tint: Theme.accent, section: "", tag: "DAILY",
          page: "DailyPage", keywords: "streak today",
          subtitle: "Today's 30 questions: arithmetic, 80 in 8, sequences, probability, options, order book and "
                    + "Fermi. Same set for everyone, new each day." },
        { key: "review", name: "Review Mistakes", glyph: "↺", tint: Theme.warning, section: "", tag: "REVIEW",
          page: "ReviewPage", keywords: "deck leitner wrong",
          subtitle: "Wrong answers come back after 1, 3 and 7 days until you've got them right three times." },
        { key: "zetamac", name: "Zetamac Arithmetic", glyph: "±", tint: Theme.accent, section: "MENTAL MATHS",
          tag: "SPEED", page: "ZetamacPage", keywords: "arithmetic speed drill",
          subtitle: "Classic 120-second drill. + − × ÷, auto-advances on the right answer." },
        { key: "eighty", name: "80 in 8", glyph: "80", tint: Theme.orange, section: "MENTAL MATHS", tag: "TEST",
          page: "EightyPage", keywords: "eighty mental maths decimals fractions percentages",
          subtitle: "80 multiple-choice mental-maths questions in 8 minutes: decimals, fractions, "
                    + "percentages, multi-step sums. A new random paper every time." },
        { key: "sequences", name: "Number Sequences", glyph: "1 2 ?", tint: Theme.blue, section: "MENTAL MATHS",
          tag: "TEST", page: "QuizPage", props: { kind: "sequences" }, keywords: "next term puzzle",
          subtitle: "20 next-term puzzles in 10 minutes: second differences, interleaving, recurrences." },
        { key: "probability", name: "Probability & EV", glyph: "%", tint: Theme.warning,
          section: "PROBABILITY & RISK", tag: "ESTIMATE", page: "QuizPage", props: { kind: "probability" },
          keywords: "expected value odds",
          subtitle: "Probability and expected-value questions: half need the exact answer, half a good estimate." },
        { key: "balloons", name: "Balloon Risk", glyph: "◉", tint: Theme.danger, section: "PROBABILITY & RISK",
          tag: "RISK", page: "BalloonPage", keywords: "pump pop bank",
          subtitle: "Pump ten balloons for points and bank before they pop. "
                    + "Four colours, each with its own secret pop chance." },
        { key: "betting", name: "Edge & Sizing", glyph: "f*", tint: Theme.accent, section: "PROBABILITY & RISK",
          tag: "SIZING", page: "BettingPage", keywords: "kelly bankroll gamble bet",
          subtitle: "20 gambles and a $1,000 bankroll. Work out the odds, spot the bad bets and size the "
                    + "good ones. Scored against the Kelly criterion." },
        { key: "market", name: "Market Making", glyph: "⇅", tint: Theme.accent, section: "TRADING",
          tag: "INTERVIEW", page: "MarketPage", keywords: "bid ask spread dice cards quote",
          subtitle: "Quote a bid and ask on a hidden sum of dice or cards as it is revealed. "
                    + "A sharp trader picks you off; customers pay your spread." },
        { key: "fermi", name: "Fermi Markets", glyph: "10ⁿ", tint: Theme.blue, section: "TRADING",
          tag: "ESTIMATE", page: "FermiPage", keywords: "estimate range order of magnitude",
          subtitle: "Make a market on ten unknowns, from 2³⁷ to the distance to the Moon. Quote an honest 80% "
                    + "range: tight and right scores best." },
        { key: "orderbook", name: "Order Book", glyph: "▤", tint: Theme.orange, section: "TRADING", tag: "BOOK",
          page: "OrderBookPage", keywords: "depth ladder tape microprice queue",
          subtitle: "20 questions on reading a depth ladder and trade tape: spread, mid, microprice, sweep prices, "
                    + "queue position and the book after each order." },
        { key: "etf", name: "ETF Arbitrage", glyph: "≈", tint: Theme.blue, section: "TRADING", tag: "SIMULATION",
          page: "EtfPage", keywords: "arb hedge delta stocks",
          subtitle: "Two minutes of live quotes. Trade the ETF against its three stocks when it lags, "
                    + "and keep your delta hedged." },
        { key: "options", name: "Options Basics", glyph: "Δ", tint: Theme.warning, section: "TRADING",
          tag: "OPTIONS", page: "OptionsPage", keywords: "greeks delta put call parity straddle",
          subtitle: "20 options questions in 10 minutes: payoffs, put-call parity, spreads, straddles, "
                    + "delta hedging and the Greeks. Starts easy, gets harder." },
        { key: "poker", name: "Hold'em Lab", glyph: "♠", tint: Theme.blue, section: "TRADING", tag: "POKER",
          page: "PokerHomePage", keywords: "poker holdem texas cards bots coach",
          subtitle: "No-limit Texas Hold'em against bots, with a coach that grades every decision. "
                    + "Plus drills, a beginner's course and hand history." },
        { key: "memory", name: "Memory", glyph: "▦", tint: Theme.orange, section: "GAMES", tag: "ASSESSMENT",
          page: "MemoryPage", keywords: "grid digits",
          subtitle: "Remember lit squares on a grid, or a growing string of digits. Three lives." },
        { key: "multitask", name: "Split Focus", glyph: "A|B", tint: Theme.blue, section: "GAMES",
          tag: "ASSESSMENT", page: "MultitaskPage", keywords: "multitask multitasking gauges letters",
          subtitle: "Three minutes of multitasking: check equations while keeping drifting gauges in their "
                    + "bands, then catch the target letter too." }
    ]

    function findGame(key) {
        return games.find(g => g.key === key)
    }

    function matches(game, text) {
        const hay = (game.name + " " + game.tag + " " + game.section + " " + game.keywords + " " + game.subtitle)
                    .toLowerCase()
        return text.toLowerCase().split(/\s+/).every(w => w === "" || hay.indexOf(w) >= 0)
    }

    // [{ title, items }]: the four sections, or a single list of search results.
    function groups(text) {
        if (text.trim() !== "")
            return [{ title: "RESULTS", items: games.filter(g => matches(g, text)) }]
        return sectionNames.map(s => ({ title: s, items: games.filter(g => g.section === s) }))
    }

    function openSearch() {
        searchOpen = true
        search.forceActiveFocus()
    }

    function closeSearch() {
        query = ""
        searchOpen = false
        search.focus = false
    }

    // Back (Android's button) closes the sheet, then leaves a search, before the app goes anywhere else.
    function handleBack() {
        if (sheet.opened) {
            sheet.close()
            return true
        }
        if (searchOpen || query !== "") {
            closeSearch()
            return true
        }
        return false
    }

    function open(game) {
        if (sheet.opened)
            sheet.close()
        page.StackView.view.push(Qt.resolvedUrl(game.page + ".qml"), game.props || {})
    }

    function scoreText(v) {
        return Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
    }

    // The stat line shown in a game's sheet. Callers read the stores' revisions so the text follows new scores.
    function statFor(key) {
        switch (key) {
        case "daily": {
            const d = StatsStore.dailySummary(StatsStore.today)
            if (d.days === 0)
                return ""
            const days = d.streak + (d.streak === 1 ? " day" : " days")
            if (d.doneToday)
                return "Streak " + days + "  ·  Today " + scoreText(d.todayScore) + " / 30"
            return d.streak > 0 ? "Streak " + days + ": do today's to keep it" : "Last streak over: start a new one"
        }
        case "review": {
            const s = MistakeDeck.summary(StatsStore.today)
            return s.total > 0 ? s.due + " due  ·  " + s.active + " in deck  ·  " + s.retired + " mastered" : ""
        }
        case "zetamac":
            return StatsStore.hasScores("zetamac")
                   ? "Best: " + StatsStore.best("zetamac").toFixed(0) + "  ·  Avg (last 10): "
                     + StatsStore.average("zetamac", 10).toFixed(1)
                   : ""
        case "eighty":
            return StatsStore.hasScores("eighty")
                   ? "Best: " + StatsStore.best("eighty").toFixed(0) + " / 80  ·  Avg (last 10): "
                     + StatsStore.average("eighty", 10).toFixed(1)
                   : ""
        case "sequences":
            return StatsStore.hasScores("sequences") ? "Best: " + StatsStore.best("sequences").toFixed(0) + " / 20" : ""
        case "probability":
            return StatsStore.hasScores("probability") ? "Best: " + StatsStore.best("probability").toFixed(0) + " / 24" : ""
        case "balloons":
            return StatsStore.hasScores("balloons-hidden") ? "Best: " + StatsStore.best("balloons-hidden").toFixed(0) : ""
        case "betting": {
            if (!StatsStore.hasScores("betting"))
                return ""
            const b = Math.round(StatsStore.best("betting"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b) + "% Kelly"
        }
        case "market": {
            if (!StatsStore.hasScores("market"))
                return ""
            const b = StatsStore.best("market"), a = StatsStore.average("market", 10)
            return "Best P&L: " + (b >= 0 ? "+" : "") + b.toFixed(1) + "  ·  Avg: " + (a >= 0 ? "+" : "") + a.toFixed(1)
        }
        case "fermi":
            return StatsStore.hasScores("fermi")
                   ? "Best: " + StatsStore.best("fermi").toFixed(0) + " / 1000  ·  Avg (last 10): "
                     + StatsStore.average("fermi", 10).toFixed(0)
                   : ""
        case "orderbook":
            return StatsStore.hasScores("orderbook") ? "Best: " + StatsStore.best("orderbook").toFixed(0) + " / 20" : ""
        case "etf":
            return StatsStore.hasScores("etf") ? "Best P&L: $" + StatsStore.best("etf").toFixed(0) : ""
        case "options":
            return StatsStore.hasScores("options") ? "Best: " + StatsStore.best("options").toFixed(0) + " / 20" : ""
        case "poker": {
            const s = PokerData.summary()
            return s.hands > 0 ? s.hands + " hands played · " + (s.bb100 >= 0 ? "+" : "") + s.bb100.toFixed(1) + " bb/100" : ""
        }
        case "memory": {
            const parts = []
            if (StatsStore.hasScores("memory-grid"))
                parts.push("Grid best: " + StatsStore.best("memory-grid").toFixed(0))
            if (StatsStore.hasScores("memory-digits"))
                parts.push("Digits best: " + StatsStore.best("memory-digits").toFixed(0))
            return parts.join("  ·  ")
        }
        case "multitask": {
            if (!StatsStore.hasScores("multitask"))
                return ""
            const b = Math.round(StatsStore.best("multitask"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b)
        }
        }
        return ""
    }

    // Small badges on the icons: today's workout done, review cards due.
    function badgeFor(key) {
        if (key === "daily")
            return daily.doneToday ? "✓" : ""
        if (key === "review")
            return dueCount > 0 ? String(dueCount) : ""
        return ""
    }

    component SectionLabel: Label {
        color: Theme.textMuted
        font.pixelSize: 12
        font.bold: true
        font.letterSpacing: 1.2
    }

    // One icon in the launcher grid: tap to open, touch and hold for details.
    component LauncherCell: Item {
        id: cell
        required property var modelData
        width: page.cellWidth
        implicitHeight: cellColumn.implicitHeight + 16

        Rectangle {
            anchors.fill: parent
            anchors.margins: 2
            radius: 16
            color: Theme.surfaceHigh
            opacity: cellArea.pressed ? 0.8 : 0
            Behavior on opacity { NumberAnimation { duration: 120 } }
        }

        Column {
            id: cellColumn
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            width: parent.width - 8
            spacing: 6

            AppIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                size: page.cellWidth >= 84 ? 60 : 56
                glyph: cell.modelData.glyph
                tint: cell.modelData.tint
                badge: page.badgeFor(cell.modelData.key)
                badgeColor: cell.modelData.key === "daily" ? Theme.accent : Theme.danger
                badgeTextColor: cell.modelData.key === "daily" ? Theme.accentText : Theme.highlightInk
                scale: cellArea.pressed ? 0.92 : 1
                Behavior on scale { NumberAnimation { duration: 120 } }
            }
            Label {
                width: parent.width
                text: cell.modelData.name
                color: Theme.text
                font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                lineHeight: 1.05
            }
        }

        MouseArea {
            id: cellArea
            anchors.fill: parent
            onClicked: page.open(cell.modelData)
            onPressAndHold: sheet.show(cell.modelData)
        }
    }

    PageColumn {
        id: body
        anchors.fill: parent
        spacing: 14

        TextField {
            id: search
            Layout.fillWidth: true
            visible: page.showSearch
            Material.containerStyle: Material.Filled
            placeholderText: "Search games"
            inputMethodHints: Qt.ImhNoPredictiveText
            rightPadding: clearButton.visible ? clearButton.width + 4 : 16
            text: page.query
            onTextEdited: page.query = text
            Keys.onEscapePressed: page.closeSearch()

            ToolButton {
                id: clearButton
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: search.text !== "" || page.compact
                text: "✕"
                font.pixelSize: 16
                Accessible.name: "Clear search"
                onClicked: page.closeSearch()
            }
        }

        // ---- Today ----
        GridLayout {
            Layout.fillWidth: true
            visible: page.query.trim() === ""
            columns: page.wide ? 2 : 1
            columnSpacing: 12
            rowSpacing: 10

            // Daily Workout: streak, the last seven days and today's score (or Start).
            Rectangle {
                id: dailyCard
                Layout.fillWidth: true
                implicitHeight: dailyColumn.implicitHeight + 28
                radius: 20
                color: dailyArea.pressed ? Theme.surfaceHigh : Theme.surface
                border.color: Theme.border

                MouseArea {
                    id: dailyArea
                    anchors.fill: parent
                    onClicked: page.open(page.findGame("daily"))
                    onPressAndHold: sheet.show(page.findGame("daily"))
                }

                ColumnLayout {
                    id: dailyColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        AppIcon {
                            size: 44
                            glyph: "☀"
                            tint: Theme.accent
                            badge: page.badgeFor("daily")
                            badgeColor: Theme.accent
                            badgeTextColor: Theme.accentText
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: "Daily Workout"
                                color: Theme.text
                                font.pixelSize: 16
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: page.daily.days === 0 ? "30 questions a day"
                                      : page.daily.streak > 0
                                        ? "Streak " + page.daily.streak + (page.daily.streak === 1 ? " day" : " days")
                                        : "Start a new streak"
                                color: page.daily.streak > 0 ? Theme.accent : Theme.textMuted
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }
                        ColumnLayout {
                            visible: page.daily.doneToday === true
                            spacing: 0
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: page.daily.doneToday ? page.scoreText(page.daily.todayScore) + " / 30" : ""
                                color: Theme.text
                                font.pixelSize: 18
                                font.bold: true
                            }
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: "today"
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                        }
                        AccentButton {
                            visible: page.daily.doneToday !== true
                            Layout.fillWidth: false
                            implicitHeight: 40
                            implicitWidth: 84
                            font.pixelSize: 14
                            text: "Start"
                            onClicked: page.open(page.findGame("daily"))
                        }
                    }

                    // The last seven days, today on the right.
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !page.compact
                        spacing: 0
                        Repeater {
                            model: page.daily.week
                            ColumnLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 3
                                Rectangle {
                                    Layout.alignment: Qt.AlignHCenter
                                    implicitWidth: 18
                                    implicitHeight: 18
                                    radius: 9
                                    color: modelData.done ? Theme.accent : "transparent"
                                    border.width: modelData.today ? 2 : 1
                                    border.color: modelData.today || modelData.done ? Theme.accent : Theme.border
                                }
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: modelData.label
                                    color: modelData.today ? Theme.text : Theme.textMuted
                                    font.pixelSize: 11
                                    font.bold: modelData.today
                                }
                            }
                        }
                    }
                }
            }

            // Review Mistakes: a compact card with the number of cards due.
            Rectangle {
                Layout.fillWidth: !page.wide
                Layout.fillHeight: page.wide
                Layout.preferredWidth: page.stackedReview ? 210 : page.wide ? Math.round((page.columnWidth - 12) * 0.44) : -1
                implicitHeight: 64
                radius: 20
                color: reviewArea.pressed ? Theme.surfaceHigh : Theme.surface
                border.color: Theme.border

                MouseArea {
                    id: reviewArea
                    anchors.fill: parent
                    onClicked: page.open(page.findGame("review"))
                    onPressAndHold: sheet.show(page.findGame("review"))
                }

                // A row on phones; stacked when it sits beside the Daily Workout card.
                GridLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: page.stackedReview ? 14 : 10
                    anchors.topMargin: page.stackedReview ? 14 : 0
                    anchors.bottomMargin: page.stackedReview ? 14 : 0
                    columns: page.stackedReview ? 1 : 4
                    columnSpacing: 12
                    rowSpacing: 8
                    AppIcon {
                        size: page.wide ? 44 : 36
                        glyph: "↺"
                        tint: Theme.warning
                        badge: page.wide ? page.badgeFor("review") : ""
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: page.stackedReview ? Qt.AlignTop : Qt.AlignVCenter
                        spacing: 1
                        Label {
                            Layout.fillWidth: true
                            text: "Review Mistakes"
                            color: Theme.text
                            font.pixelSize: 15
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.dueCount > 0
                                  ? (page.wide ? (page.dueCount === 1 ? "1 card due today" : page.dueCount + " cards due today")
                                               : page.deck.active + " in deck  ·  " + page.deck.retired + " mastered")
                                  : page.deck.active > 0 ? "Nothing due today" : "No mistakes saved yet"
                            color: page.wide && page.dueCount > 0 ? Theme.warning : Theme.textMuted
                            font.pixelSize: 13
                            elide: Text.ElideRight
                        }
                    }
                    Rectangle {
                        visible: !page.wide && page.dueCount > 0
                        implicitHeight: 24
                        implicitWidth: Math.max(24, dueLabel.implicitWidth + 16)
                        radius: 12
                        color: Theme.danger
                        Label {
                            id: dueLabel
                            anchors.centerIn: parent
                            text: page.dueCount + " due"
                            color: Theme.highlightInk
                            font.pixelSize: 12
                            font.bold: true
                        }
                    }
                    Label {
                        visible: !page.stackedReview
                        text: "›"
                        color: Theme.textMuted
                        font.pixelSize: 24
                    }
                    Item {
                        visible: page.stackedReview
                        Layout.fillHeight: true
                    }
                }
            }
        }

        // ---- Launcher grid ----
        Repeater {
            model: page.groups(page.query)

            ColumnLayout {
                id: section
                required property var modelData
                Layout.fillWidth: true
                visible: modelData.items.length > 0
                spacing: 2

                SectionLabel {
                    Layout.leftMargin: 4
                    text: section.modelData.title
                }
                Grid {
                    columns: page.columns
                    Repeater {
                        model: section.modelData.items
                        LauncherCell {}
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: 24
            visible: page.query.trim() !== "" && page.groups(page.query)[0].items.length === 0
            text: "No games match “" + page.query.trim() + "”"
            color: Theme.textMuted
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: 4
            visible: page.query.trim() === ""
            text: "Touch and hold a game for details"
            color: Theme.textMuted
            opacity: 0.7
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // A bottom sheet with a game's description and best score.
    Popup {
        id: sheet
        property var game: null

        function show(g) {
            game = g
            open()
        }

        parent: Overlay.overlay
        modal: true
        // Takes the keyboard focus so Escape (and Android's back button) closes it.
        focus: true
        dim: true
        Overlay.modal: Rectangle { color: Qt.rgba(0, 0, 0, 0.55) }
        width: parent ? Math.min(parent.width, 560) : 0
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? parent.height - height : 0
        padding: 0

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120 }
        }

        background: Rectangle {
            color: Theme.surfaceHigh
            topLeftRadius: 28
            topRightRadius: 28
        }

        contentItem: ColumnLayout {
            spacing: 12

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 12
                implicitWidth: 32
                implicitHeight: 4
                radius: 2
                color: Theme.textMuted
                opacity: 0.5
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                spacing: 14
                AppIcon {
                    size: 52
                    glyph: sheet.game ? sheet.game.glyph : ""
                    tint: sheet.game ? sheet.game.tint : Theme.accent
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        Layout.fillWidth: true
                        text: sheet.game ? sheet.game.name : ""
                        color: Theme.text
                        font.pixelSize: 19
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        implicitHeight: tagLabel.implicitHeight + 6
                        implicitWidth: tagLabel.implicitWidth + 14
                        radius: height / 2
                        color: Theme.tint(sheet.game ? sheet.game.tint : Theme.accent, 0.15)
                        Label {
                            id: tagLabel
                            anchors.centerIn: parent
                            text: sheet.game ? sheet.game.tag : ""
                            color: sheet.game ? sheet.game.tint : Theme.accent
                            font.pixelSize: 10
                            font.bold: true
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                text: sheet.game ? sheet.game.subtitle : ""
                color: Theme.textMuted
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }

            Label {
                id: statLabel
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                // Compiled bindings drop a bare `X.revision` statement, so the revisions are read in a condition.
                readonly property string stat: sheet.game && StatsStore.revision >= 0 && MistakeDeck.revision >= 0
                                               && PokerData.revision >= 0 ? page.statFor(sheet.game.key) : ""
                text: stat !== "" ? stat : "No scores yet"
                color: stat !== "" && sheet.game ? sheet.game.tint : Theme.textMuted
                font.pixelSize: 13
                font.bold: stat !== ""
                wrapMode: Text.WordWrap
            }

            AccentButton {
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.topMargin: 4
                Layout.bottomMargin: 20 + DeviceInsets.bottom
                fill: sheet.game ? sheet.game.tint : Theme.accent
                textColor: Theme.highlightInk
                text: "Open"
                onClicked: page.open(sheet.game)
            }
        }
    }
}
