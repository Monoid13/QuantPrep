import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Balloon Risk"
    background: Rectangle { color: Theme.background }

    readonly property var balloonColors: ["#3DDC97", "#5AA9FF", "#FFC861", "#FF6B6B"]
    readonly property string statsKey: game.hiddenOdds ? "balloons-hidden" : "balloons"
    property bool newBest: false

    // After a pop or a bank the outcome stays on screen briefly and input is locked, so a fast
    // tap does not pump the next balloon by accident.
    property string outcomeText: ""
    property string outcomeDetail: ""
    property color outcomeColor: Theme.text
    readonly property bool cooling: cooldown.running

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        cooldown.stop()
        game.start()
        page.forceActiveFocus()
    }

    function pump() {
        if (game.running && !cooling)
            game.pump()
    }

    function bank() {
        if (game.running && !cooling)
            game.bank()
    }

    function percent(p) {
        return (p * 100).toFixed(p < 0.1 ? 1 : 0) + "%"
    }

    BalloonGame {
        id: game
        onInflated: balloon.bump()
        onPopped: (lost) => {
            page.outcomeText = "POP!"
            page.outcomeDetail = lost > 0 ? "Lost " + lost : "Popped on the first pump"
            page.outcomeColor = Theme.danger
            cooldown.restart()
        }
        onBanked: (points) => {
            page.outcomeText = "+" + points
            page.outcomeDetail = "Banked"
            page.outcomeColor = Theme.accent
            cooldown.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            optimalExpected: optimalExpected,
            decisionExpected: decisionExpected
        })
    }

    Timer {
        id: cooldown
        interval: 750
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        if (event.key === Qt.Key_Space || event.key === Qt.Key_Up || event.key === Qt.Key_P) {
            page.pump()
            event.accepted = true
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_B) {
            page.bank()
            event.accepted = true
        }
    }

    StackLayout {
        anchors.fill: parent
        // Keep the last balloon's outcome on screen before the results.
        currentIndex: game.running || (game.finished && page.cooling) ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "Ten balloons. Each pump adds points to the balloon, but may pop it and lose them all. "
                      + "Bank whenever you like to keep what it holds. Score as much as you can."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Mode"
                spacing: 8

                Repeater {
                    model: [
                        { hidden: false, name: "Known odds",
                          about: "Each colour's pop chance is shown. Find the best stopping point." },
                        { hidden: true, name: "Hidden odds",
                          about: "Assessment style. Pop chances change every game and stay secret: "
                                 + "estimate them from the pops you see." }
                    ]
                    Rectangle {
                        required property var modelData
                        readonly property bool selected: game.hiddenOdds === modelData.hidden
                        Layout.fillWidth: true
                        implicitHeight: modeColumn.implicitHeight + 20
                        radius: 12
                        color: selected ? Theme.tint(Theme.accent, 0.12) : Theme.surfaceHigh
                        border.color: selected ? Theme.accent : Theme.border
                        border.width: selected ? 2 : 1

                        ColumnLayout {
                            id: modeColumn
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.margins: 12
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    font.bold: true
                                    font.pixelSize: 16
                                }
                                Label {
                                    readonly property string key: modelData.hidden ? "balloons-hidden" : "balloons"
                                    text: { StatsStore.revision; return StatsStore.hasScores(key) ? "Best " + StatsStore.best(key).toFixed(0) : "" }
                                    color: Theme.accent
                                    font.bold: true
                                    font.pixelSize: 13
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.about
                                color: Theme.textMuted
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: game.hiddenOdds = modelData.hidden
                        }
                    }
                }
            }

            SectionCard {
                title: "Balloons"
                Label {
                    Layout.fillWidth: true
                    text: "Each balloon is one of four colours at random. Riskier colours pay more per pump."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
                Repeater {
                    model: game.types
                    TypeRow {
                        required property var modelData
                        required property int index
                        info: modelData
                        tint: page.balloonColors[index]
                        detail: game.hiddenOdds ? "Pop chance ?" : "Pops " + page.percent(modelData.popChance) + " per pump"
                    }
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

            ColumnLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 8
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Balloon " + Math.min(game.index + 1, game.balloonCount) + " / " + game.balloonCount
                        color: Theme.textMuted
                    }
                    Item { Layout.fillWidth: true }
                    Label { text: "Score"; color: Theme.textMuted }
                    Label { text: game.score; font.pixelSize: 22; font.bold: true; color: Theme.accent }
                }

                // One dot per balloon: filled once done, ✕ when it popped.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: game.balloonCount
                        Rectangle {
                            required property int index
                            readonly property var record: index < game.history.length ? game.history[index] : null
                            Layout.fillWidth: true
                            implicitHeight: 18
                            radius: 9
                            color: record ? Theme.tint(page.balloonColors[record.type], record.popped ? 0.25 : 0.9)
                                          : index === game.index && game.running ? Theme.surfaceHigh : "transparent"
                            border.color: record ? page.balloonColors[record.type]
                                                 : index === game.index ? page.balloonColors[game.type] : Theme.border
                            Label {
                                anchors.centerIn: parent
                                visible: record !== null && record.popped
                                text: "✕"
                                font.pixelSize: 10
                                font.bold: true
                                color: Theme.danger
                            }
                        }
                    }
                }

                // ---- The balloon ----
                Item {
                    id: stage
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 160

                    Balloon {
                        id: balloon
                        visible: game.running && !page.cooling
                        color: page.balloonColors[game.type]
                        pot: game.pot
                        // Grows quickly at first, then slower; the riskiest colours fill the stage sooner.
                        readonly property real reach: Math.min(stage.width * 0.8, stage.height * 0.78)
                        readonly property real growth: [0.045, 0.07, 0.11, 0.16][game.type]
                        size: reach * Math.min(1, 0.32 + growth * Math.sqrt(game.pumps) * 2.2)
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: stage.height * 0.04
                    }

                    ColumnLayout {
                        anchors.centerIn: parent
                        visible: page.cooling
                        spacing: 2
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.outcomeText
                            color: page.outcomeColor
                            font.pixelSize: Math.min(72, stage.height * 0.3)
                            font.bold: true
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.outcomeDetail
                            color: Theme.textMuted
                            font.pixelSize: 16
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    readonly property var info: game.types[game.type]
                    text: !info ? "" : info.name + "  ·  +" + info.points + " per pump  ·  "
                                       + (info.revealed ? page.percent(info.popChance) + " pop chance"
                                                        : "pop chance hidden")
                    color: page.balloonColors[game.type]
                    font.bold: true
                    wrapMode: Text.WordWrap
                }

                // Hidden odds: what this game has shown so far, to estimate from.
                GridLayout {
                    Layout.fillWidth: true
                    visible: game.hiddenOdds
                    columns: 2
                    columnSpacing: 8
                    rowSpacing: 4
                    Repeater {
                        model: game.types
                        RowLayout {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 6
                            Rectangle {
                                implicitWidth: 10
                                implicitHeight: 10
                                radius: 5
                                color: page.balloonColors[index]
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.seenPops + " pop" + (modelData.seenPops === 1 ? "" : "s") + " in "
                                      + modelData.seenPumps + " pump" + (modelData.seenPumps === 1 ? "" : "s")
                                color: Theme.textMuted
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    AccentButton {
                        Layout.preferredWidth: 1
                        implicitHeight: 64
                        text: "Pump"
                        font.pixelSize: 20
                        enabled: game.running && !page.cooling
                        onClicked: page.pump()
                    }
                    AccentButton {
                        Layout.preferredWidth: 1
                        implicitHeight: 64
                        text: game.pumps > 0 ? "Bank " + game.pot : "Bank"
                        font.pixelSize: 20
                        fill: Theme.blue
                        enabled: game.running && !page.cooling && game.pumps > 0
                        onClicked: page.bank()
                    }
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: game.hiddenOdds ? "Score · hidden odds" : "Score · known odds"
                value: game.score
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : "Best " + (StatsStore.revision, StatsStore.best(page.statsKey).toFixed(0))
            }

            RowLayout {
                spacing: 10
                StatTile {
                    label: "Your plan EV"
                    value: game.decisionExpected.toFixed(1)
                }
                StatTile {
                    label: "Optimal EV"
                    value: game.optimalExpected.toFixed(1)
                }
                StatTile {
                    label: "Efficiency"
                    valueColor: Theme.accent
                    value: game.optimalExpected > 0
                           ? Math.round(100 * game.decisionExpected / game.optimalExpected) + "%" : "—"
                }
            }

            Label {
                Layout.fillWidth: true
                text: "Luck decides the score; the plan decides the EV. Each balloon is valued as if you had "
                      + "always stopped where you did, so a good plan scores well even when a balloon pops."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Balloons"
                spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.fillWidth: true; text: "Pumps (best); + = popped"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: "EV"; color: Theme.textMuted; font.pixelSize: 12 }
                    Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: "Points"; color: Theme.textMuted; font.pixelSize: 12 }
                }
                Repeater {
                    model: game.history
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Rectangle {
                            implicitWidth: 14
                            implicitHeight: 14
                            radius: 7
                            color: page.balloonColors[modelData.type]
                        }
                        Label {
                            Layout.fillWidth: true
                            // A popped balloon only shows you meant to go at least that far.
                            readonly property int diff: modelData.pumps - modelData.optimalPumps
                            readonly property bool judged: !modelData.popped || diff > 0
                            text: modelData.pumps + (modelData.popped ? "+" : "") + " (" + modelData.optimalPumps + ")"
                                  + (!judged || diff === 0 ? "" : diff > 0 ? "  too far" : "  too soon")
                            color: !judged || diff === 0 ? Theme.text
                                   : Math.abs(diff) <= 1 ? Theme.textMuted : Theme.orange
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.preferredWidth: 56
                            horizontalAlignment: Text.AlignRight
                            text: modelData.expected.toFixed(1)
                            color: Theme.textMuted
                        }
                        Label {
                            Layout.preferredWidth: 56
                            horizontalAlignment: Text.AlignRight
                            text: modelData.popped ? "POP" : "+" + modelData.points
                            color: modelData.popped ? Theme.danger : Theme.accent
                            font.bold: true
                        }
                    }
                }
            }

            SectionCard {
                title: game.hiddenOdds ? "This game's odds" : "Odds"
                Repeater {
                    model: game.types
                    TypeRow {
                        required property var modelData
                        required property int index
                        info: modelData
                        tint: page.balloonColors[index]
                        detail: !modelData.revealed ? "" : page.percent(modelData.popChance) + " · best " + modelData.optimalPumps
                                + " · EV " + modelData.optimalValue.toFixed(1)
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "With pop chance p, one more pump wins one pump's points with probability 1 − p and "
                          + "loses the k already in the balloon with probability p. Keep pumping while "
                          + "k < (1 − p) / p."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: { StatsStore.revision; return [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.accent }] }
                }
            }

            AccentButton {
                text: "Play again"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Change mode"
                onClicked: game.reset()
            }
        }
    }

    component TypeRow: RowLayout {
        property var info
        property color tint
        property string detail
        Layout.fillWidth: true
        spacing: 10
        Rectangle {
            implicitWidth: 14
            implicitHeight: 14
            radius: 7
            color: tint
        }
        Label {
            text: info ? info.name : ""
            font.bold: true
            Layout.preferredWidth: 60
        }
        Label {
            text: info ? "+" + info.points + "/pump" : ""
            color: Theme.textMuted
            Layout.preferredWidth: 60
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            text: detail
            color: Theme.textMuted
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }

    component Balloon: Item {
        id: b
        property color color
        property int pot
        property real size: 100
        width: size * 0.86
        height: size * 1.25

        function bump() { wobble.restart() }

        Behavior on size { NumberAnimation { duration: 120; easing.type: Easing.OutBack } }

        // String
        Rectangle {
            width: 2
            height: b.height * 0.22
            color: Theme.textMuted
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
        }
        // Knot
        Rectangle {
            width: b.size * 0.09
            height: width
            rotation: 45
            color: Qt.darker(b.color, 1.25)
            anchors.horizontalCenter: parent.horizontalCenter
            y: body.height - height * 0.55
        }
        Rectangle {
            id: body
            width: b.width
            height: b.size
            radius: width / 2
            color: b.color
            transform: Scale {
                id: squash
                origin.x: body.width / 2
                origin.y: body.height
                yScale: 1.1
            }
            // Shine
            Rectangle {
                x: body.width * 0.2
                y: body.height * 0.14
                width: body.width * 0.18
                height: body.height * 0.26
                radius: width / 2
                rotation: 25
                color: Qt.rgba(1, 1, 1, 0.35)
            }
            Label {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -body.height * 0.04
                text: b.pot
                color: "#10141C"
                font.pixelSize: Math.max(16, body.width * 0.28)
                font.bold: true
            }
        }

        SequentialAnimation {
            id: wobble
            NumberAnimation { target: squash; property: "yScale"; to: 1.02; duration: 60 }
            NumberAnimation { target: squash; property: "yScale"; to: 1.1; duration: 160; easing.type: Easing.OutBack }
        }
    }
}
