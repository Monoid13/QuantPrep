import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Fermi Markets"
    background: Rectangle { color: Theme.background }

    readonly property string statsKey: "fermi"
    property bool newBest: false

    // What is typed into the two fields, and which one the keypad writes to.
    property string bidText: ""
    property string askText: ""
    property bool editingAsk: false
    // A suffix ends a number: the next digit typed into that field starts it again.
    property bool bidDone: false
    property bool askDone: false
    // After each quote the truth stays on screen until Next.
    property bool revealing: false
    property real clockLeft: game.shotSeconds

    readonly property var bidValue: game.parse(bidText)
    readonly property var askValue: game.parse(askText)
    readonly property bool marketValid: bidValue !== undefined && askValue !== undefined && askValue >= bidValue
    readonly property string marketError: bidValue !== undefined && askValue !== undefined && askValue < bidValue
                                          ? "Ask must be at least the bid" : ""

    function handleBack() {
        // On the last reveal the game is already recorded: Back goes on to the results.
        if (revealing && game.finished) {
            next()
            return true
        }
        if (game.running || revealing) {
            revealing = false
            game.reset()
            return true
        }
        return false
    }

    function clearFields() {
        bidText = ""
        askText = ""
        bidDone = false
        askDone = false
        editingAsk = false
    }

    function begin() {
        newBest = false
        revealing = false
        clearFields()
        clockLeft = game.shotSeconds
        game.start()
        page.forceActiveFocus()
    }

    function next() {
        revealing = false
        clearFields()
        clockLeft = game.shotSeconds
        page.forceActiveFocus()
    }

    function end() {
        revealing = false
        clearFields()
        game.reset()
    }

    function submit() {
        if (game.running && !revealing && marketValid)
            game.quote(bidValue, askValue)
        page.forceActiveFocus()
    }

    // One key from the keypad or the keyboard: a digit, ".", "back", "clear", or a suffix k, M, B, T.
    function press(key) {
        if (!game.running || revealing)
            return
        let text = editingAsk ? askText : bidText
        let done = editingAsk ? askDone : bidDone
        if (key === "clear") {
            clearFields()
            return
        }
        if (key === "back") {
            text = text.slice(0, -1)
            done = false
        } else if (/^[kMBT]$/.test(key)) {
            if (!/[0-9]/.test(text))
                return
            text = text.replace(/[kMBT]$/, "") + key
            done = true
        } else {
            if (done) {
                text = ""
                done = false
            }
            if (key === "." && text.indexOf(".") >= 0)
                return
            if (text.length >= 12)
                return
            text = (key === "." && text === "" ? "0" : text) + key
        }
        if (editingAsk) {
            askText = text
            askDone = done
        } else {
            bidText = text
            bidDone = done
            // A suffix finishes the bid: move on to the ask.
            if (done && /[kMBT]$/.test(text))
                editingAsk = true
        }
    }

    // " km", or "% a day" straight after the number.
    function unitSuffix(unit) {
        return unit === "" ? "" : unit.charAt(0) === "%" ? unit : " " + unit
    }

    function shortValue(v) {
        return v === undefined ? "" : game.formatShort(v)
    }

    FermiMarkets {
        id: game
        onRevealed: page.revealing = true
        onGameOver: page.newBest = StatsStore.record(page.statsKey, total, {
            hits: hits, quoted: quoted, medianWidth: medianWidthFactor
        })
    }

    // Shot clock: running out scores nothing. Stopped while the truth is shown.
    Timer {
        interval: 100
        repeat: true
        running: game.running && game.shotClock && !page.revealing
        onTriggered: {
            page.clockLeft = Math.max(0, page.clockLeft - 0.1)
            if (page.clockLeft <= 0)
                game.timeout()
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.revealing) {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                page.next()
                event.accepted = true
            } else if (event.key === Qt.Key_Escape) {
                if (game.finished)
                    page.next()
                else
                    page.end()
                event.accepted = true
            }
            return
        }
        if (!game.running)
            return
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            page.press(String(event.key - Qt.Key_0))
        else if (event.key === Qt.Key_Period || event.key === Qt.Key_Comma)
            page.press(".")
        else if (event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete)
            page.press("back")
        else if (event.key === Qt.Key_K)
            page.press("k")
        else if (event.key === Qt.Key_M)
            page.press("M")
        else if (event.key === Qt.Key_B)
            page.press("B")
        else if (event.key === Qt.Key_T)
            page.press("T")
        else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab || event.key === Qt.Key_Left || event.key === Qt.Key_Right)
            page.editingAsk = event.key === Qt.Key_Tab ? !page.editingAsk
                            : event.key === Qt.Key_Backtab ? !page.editingAsk
                            : event.key === Qt.Key_Right
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            page.submit()
        else if (event.key === Qt.Key_Escape)
            page.end()
        else
            return
        event.accepted = true
    }

    // A tappable BID or ASK field with the number it reads as underneath.
    component QuoteField: ColumnLayout {
        id: field
        property string label: ""
        property string text: ""
        property var value
        property bool active: false
        signal tapped()

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 3

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 52
            radius: 12
            color: Theme.surface
            border.color: field.active ? Theme.accent : Theme.border
            border.width: field.active ? 2 : 1

            Label {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 10
                anchors.topMargin: 5
                text: field.label
                color: field.active ? Theme.accent : Theme.textMuted
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 1
            }
            Label {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                anchors.topMargin: 14
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                text: field.text === "" ? "—" : field.text
                color: field.text === "" ? Theme.textMuted : Theme.text
                font.pixelSize: 24
                font.bold: true
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 14
            }
            MouseArea {
                anchors.fill: parent
                onPressed: field.tapped()
            }
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            text: field.text === "" ? " "
                  : field.value === undefined ? "Not a number"
                  : "= " + game.formatFull(field.value) + page.unitSuffix(game.unit)
            color: field.text !== "" && field.value === undefined ? Theme.danger : Theme.textMuted
            font.pixelSize: 11
            elide: Text.ElideLeft
        }
    }

    StackLayout {
        anchors.fill: parent
        // Keep the last reveal on screen before the results.
        currentIndex: game.running || (game.finished && page.revealing) ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "\"Make me a market on the distance to the Moon.\" Ten unknown quantities, from 2³⁷ to facts "
                      + "about the world. For each, quote a bid (your low) and an ask (your high): a range you are 80% "
                      + "sure holds the truth. Then the truth is revealed."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "How scoring works"
                Label {
                    Layout.fillWidth: true
                    text: "Up to 100 points a question. A market costs points for its width (ask ÷ bid, counted in "
                          + "factors of 10), and a miss costs ten times as much per factor of 10 that the truth lies "
                          + "outside it. Quote your honest 80% range: tight and right scores best."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: [
                            ["Inside, ask = 2 × bid", "85"],
                            ["Inside, ask = 3 × bid", "76"],
                            ["Inside, ask = 10 × bid", "50"],
                            ["Inside, ask = 100 × bid", "0"],
                            ["Ask = 2 × bid, truth 10% above the ask", "64"],
                            ["Ask = 2 × bid, truth twice the ask", "0"]
                        ]
                        RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 12
                            Label {
                                Layout.fillWidth: true
                                text: modelData[0]
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                text: modelData[1]
                                color: modelData[1] === "0" ? Theme.danger : Theme.accent
                                font.pixelSize: 13
                                font.bold: true
                            }
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Type numbers in full or with a suffix: k = thousand, M = million, B = billion, "
                          + "T = trillion. 2.5M is 2,500,000."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Switch {
                    Layout.fillWidth: true
                    text: "60-second clock per question"
                    checked: game.shotClock
                    onToggled: game.shotClock = checked
                }
            }

            RowLayout {
                spacing: 8
                visible: { StatsStore.revision; return StatsStore.hasScores(page.statsKey) }
                StatTile {
                    label: "Best"
                    valueColor: Theme.accent
                    value: { StatsStore.revision; return StatsStore.best(page.statsKey).toFixed(0) }
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: { StatsStore.revision; return StatsStore.average(page.statsKey, 10).toFixed(0) }
                }
                StatTile {
                    label: "Played"
                    value: { StatsStore.revision; return StatsStore.plays(page.statsKey) }
                }
            }

            AccentButton {
                text: "Start"
                onClicked: page.begin()
            }
        }

        // ---- Play ----
        Item {
            id: play
            readonly property bool compact: height < 640
            readonly property var shown: game.lastRound
            readonly property bool wide: width > height * 1.2

            // Phones: one column. Landscape: the question on the left, the quote (or the reveal) on the right.
            GridLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, play.wide ? 1000 : Theme.maxContentWidth)
                columns: play.wide ? 2 : 1
                columnSpacing: 20
                rowSpacing: play.compact ? 6 : 10

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    spacing: play.compact ? 6 : 10
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: "Q " + Math.min(game.round + (page.revealing ? 0 : 1), game.rounds) + " / " + game.rounds
                            color: Theme.textMuted
                        }
                        Item { Layout.fillWidth: true }
                        Label { text: "Points"; color: Theme.textMuted }
                        Label {
                            text: game.total
                            font.pixelSize: 20
                            font.bold: true
                            color: Theme.accent
                        }
                        Button {
                            flat: true
                            text: "End"
                            implicitHeight: 36
                            topInset: 0
                            bottomInset: 0
                            focusPolicy: Qt.NoFocus
                            onClicked: page.end()
                        }
                    }

                    TimerBar {
                        Layout.fillWidth: true
                        visible: game.shotClock
                        timeLeft: page.clockLeft
                        total: game.shotSeconds
                    }

                    // The question (or, after a quote, the one just answered).
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 70
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4
                            Label {
                                Layout.fillWidth: true
                                text: page.revealing ? play.shown.category : game.category
                                color: Theme.warning
                                font.pixelSize: 11
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                text: page.revealing ? play.shown.prompt : game.prompt
                                wrapMode: Text.WordWrap
                                // Short prompts such as 2³⁷ or 16! big, sentences smaller.
                                font.pixelSize: text.length <= 24 ? 34 : Math.max(16, Math.min(22, play.width * 0.055))
                                font.bold: true
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 12
                                color: Theme.text
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                readonly property string unitText: page.revealing ? play.shown.unit : game.unit
                                visible: unitText !== ""
                                text: "(" + unitText + ")"
                                color: Theme.textMuted
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.preferredWidth: 1
                    spacing: play.compact ? 6 : 10
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !page.revealing
                        spacing: 10
                        QuoteField {
                            label: "BID (LOW)"
                            text: page.bidText
                            value: page.bidValue
                            active: !page.editingAsk
                            onTapped: { page.editingAsk = false; page.forceActiveFocus() }
                        }
                        QuoteField {
                            label: "ASK (HIGH)"
                            text: page.askText
                            value: page.askValue
                            active: page.editingAsk
                            onTapped: { page.editingAsk = true; page.forceActiveFocus() }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: !page.revealing && page.marketError !== ""
                        horizontalAlignment: Text.AlignHCenter
                        text: page.marketError
                        color: Theme.danger
                        font.pixelSize: 13
                        font.bold: true
                    }

                    // Keypad: digits, point, back and the suffixes, then Clear and Quote.
                    GridLayout {
                        Layout.fillWidth: true
                        // On phones a fixed share of the height; the question card takes what is left.
                        Layout.fillHeight: play.wide
                        Layout.preferredHeight: play.wide ? -1 : Math.max(180, Math.min(260, play.height * 0.36))
                        visible: !page.revealing
                        columns: 4
                        rowSpacing: play.compact ? 5 : 7
                        columnSpacing: 7

                        Repeater {
                            model: ["1", "2", "3", "k", "4", "5", "6", "M", "7", "8", "9", "B", ".", "0", "back", "T"]
                            KeypadButton {
                                required property string modelData
                                Layout.minimumHeight: 36
                                label: modelData === "back" ? "⌫" : modelData
                                emphasised: !/^[0-9.]$/.test(modelData)
                                onTapped: page.press(modelData)
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        visible: !page.revealing
                        spacing: 10
                        AccentButton {
                            Layout.preferredWidth: 1
                            implicitHeight: play.compact ? 46 : 52
                            outlined: true
                            focusPolicy: Qt.NoFocus
                            text: "Clear"
                            onClicked: { page.press("clear"); page.forceActiveFocus() }
                        }
                        AccentButton {
                            Layout.preferredWidth: 2
                            implicitHeight: play.compact ? 46 : 52
                            focusPolicy: Qt.NoFocus
                            enabled: page.marketValid
                            text: page.marketValid ? "Quote " + page.shortValue(page.bidValue) + " – " + page.shortValue(page.askValue) : "Quote"
                            onClicked: page.submit()
                        }
                    }

                    // The reveal replaces the keypad.
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: reveal.implicitHeight + 28
                        visible: page.revealing
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: play.shown.hit ? Theme.accent : Theme.danger
                        border.width: 2

                        ColumnLayout {
                            id: reveal
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 14
                            spacing: 6

                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: "Truth"
                                color: Theme.textMuted
                                font.pixelSize: 13
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: play.shown.truthText !== undefined ? play.shown.truthText : ""
                                font.pixelSize: 28
                                font.bold: true
                                fontSizeMode: Text.HorizontalFit
                                minimumPixelSize: 14
                                color: Theme.text
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                                text: !play.shown.quoted ? "No quote: the clock ran out"
                                      : play.shown.side === "inside" ? "Your market " + play.shown.bidText + " – " + play.shown.askText + "  ✓ inside"
                                      : play.shown.side === "above" ? "Above your ask: they buy from you at " + play.shown.askText
                                      : "Below your bid: they sell to you at " + play.shown.bidText
                                color: play.shown.hit ? Theme.accent : Theme.danger
                                font.pixelSize: 15
                                font.bold: true
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: "+" + (play.shown.points !== undefined ? play.shown.points : 0) + " points"
                                      + (play.shown.hit && play.shown.points === 0 ? " (too wide)" : "")
                                color: play.shown.points > 0 ? Theme.accent : Theme.textMuted
                                font.pixelSize: 26
                                font.bold: true
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: text !== ""
                                horizontalAlignment: Text.AlignHCenter
                                text: play.shown.explanation !== undefined ? play.shown.explanation : ""
                                color: Theme.textMuted
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    AccentButton {
                        Layout.fillWidth: true
                        visible: page.revealing
                        focusPolicy: Qt.NoFocus
                        text: game.finished ? "See results" : "Next"
                        onClicked: page.next()
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Points"
                value: game.total + " / 1000"
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                         : game.hits < 6 ? "Ranges too tight: only " + game.hits + " of 10 inside (aim for 8)"
                         : game.hits === 10 && game.medianWidthFactor > 5 ? "Every truth inside, but wide: try tighter"
                         : "Well calibrated"
            }

            RowLayout {
                spacing: 10
                StatTile {
                    label: "Inside"
                    value: game.hits + " / " + game.rounds
                    valueColor: game.hits >= 7 && game.hits <= 9 ? Theme.accent : Theme.orange
                }
                StatTile {
                    label: "Median width"
                    value: game.quoted > 0 ? "×" + (game.medianWidthFactor < 10 ? game.medianWidthFactor.toFixed(1)
                                                                              : game.formatShort(game.medianWidthFactor)) : "—"
                }
            }
            RowLayout {
                spacing: 10
                StatTile {
                    label: "Avg points"
                    value: (game.total / game.rounds).toFixed(0)
                }
                StatTile {
                    label: "Unanswered"
                    value: game.rounds - game.quoted
                    valueColor: game.rounds - game.quoted > 0 ? Theme.danger : Theme.text
                }
            }

            SectionCard {
                title: "Your markets"
                spacing: 12
                Repeater {
                    model: game.history
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Label {
                                Layout.fillWidth: true
                                text: (index + 1) + ".  " + modelData.prompt + (modelData.unit !== "" ? " (" + modelData.unit + ")" : "")
                                wrapMode: Text.WordWrap
                                font.pixelSize: 14
                            }
                            Label {
                                Layout.alignment: Qt.AlignTop
                                text: (modelData.hit ? "✓ " : "✕ ") + modelData.points
                                color: modelData.hit ? Theme.accent : Theme.danger
                                font.bold: true
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: (modelData.quoted ? "You " + modelData.bidText + " – " + modelData.askText : "No quote")
                                  + "  ·  truth " + modelData.truthText
                            color: modelData.hit ? Theme.accent : Theme.danger
                            font.pixelSize: 12
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: modelData.explanation !== ""
                            text: modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            SectionCard {
                title: "Making a good market"
                Repeater {
                    model: [
                        "Aim for an 80% range: across a game, about 8 of the 10 truths should land inside. Fewer means your ranges are too tight; all 10 with wide markets means too loose.",
                        "Before clipping at 0, this score rewards quoting exactly your own 10th and 90th percentiles: shading either way loses points on average.",
                        "Width is measured as a ratio, so 1k – 2k is as tight as 1M – 2M. A miss costs ten times more per factor of 10 than width does.",
                        "Anchors: 2¹⁰ ≈ 10³, so 2³⁷ ≈ 128 × 10⁹. A day is 86,400 s and a year about 3.16 × 10⁷ s. √252 ≈ 16, so 16% a year ≈ 1% a day. Rule of 72: money doubles in 72 ÷ r years."
                    ]
                    Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "•  " + modelData
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.blue }] }
                }
            }

            AccentButton {
                text: "New game"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Back to set-up"
                onClicked: page.end()
            }
        }
    }
}
