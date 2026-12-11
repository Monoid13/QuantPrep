import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Zetamac Arithmetic"
    background: Rectangle { color: Theme.background }

    property bool newBest: false
    readonly property var durations: [30, 60, 120, 180, 300, 600]

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        game.start()
        page.forceActiveFocus()
    }

    ZetamacGame {
        id: game
        onGameOver: page.newBest = StatsStore.record("zetamac", score,
                                                     { duration: durationSeconds, standard: usingDefaults })
        onSolved: flash.restart()
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9) {
            game.pressKey(String(event.key - Qt.Key_0))
            event.accepted = true
        } else if (event.key === Qt.Key_Backspace) {
            game.pressKey("back")
            event.accepted = true
        } else if (event.key === Qt.Key_Escape) {
            game.stop()
            event.accepted = true
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: game.running ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        PageColumn {
            Label {
                Layout.fillWidth: true
                text: "Answer as many problems as you can before time runs out. "
                      + "There is no enter key: the next problem appears as soon as you type the right answer."
                color: Theme.textMuted
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Operations"

                Switch {
                    Layout.fillWidth: true
                    text: "Addition"
                    checked: game.addition
                    onToggled: game.addition = checked
                }
                RangeRow {
                    visible: game.addition || game.subtraction
                    symbol: "+"
                    leftMin: game.addLeftMin
                    leftMax: game.addLeftMax
                    rightMin: game.addRightMin
                    rightMax: game.addRightMax
                    onEdited: (a, b, c, d) => {
                        game.addLeftMin = a; game.addLeftMax = b
                        game.addRightMin = c; game.addRightMax = d
                    }
                }
                Switch {
                    Layout.fillWidth: true
                    text: "Subtraction (addition in reverse)"
                    checked: game.subtraction
                    onToggled: game.subtraction = checked
                }
                Switch {
                    Layout.fillWidth: true
                    text: "Multiplication"
                    checked: game.multiplication
                    onToggled: game.multiplication = checked
                }
                RangeRow {
                    visible: game.multiplication || game.division
                    symbol: "×"
                    leftMin: game.mulLeftMin
                    leftMax: game.mulLeftMax
                    rightMin: game.mulRightMin
                    rightMax: game.mulRightMax
                    onEdited: (a, b, c, d) => {
                        game.mulLeftMin = a; game.mulLeftMax = b
                        game.mulRightMin = c; game.mulRightMax = d
                    }
                }
                Switch {
                    Layout.fillWidth: true
                    text: "Division (multiplication in reverse)"
                    checked: game.division
                    onToggled: game.division = checked
                }
            }

            SectionCard {
                title: "Duration"
                ComboBox {
                    Layout.fillWidth: true
                    model: page.durations.map(s => s < 60 ? s + " seconds" : (s / 60) + (s === 60 ? " minute" : " minutes"))
                    currentIndex: Math.max(0, page.durations.indexOf(game.durationSeconds))
                    onActivated: (index) => game.durationSeconds = page.durations[index]
                }
            }

            AccentButton {
                text: "Start"
                onClicked: page.begin()
            }
            AccentButton {
                visible: !game.usingDefaults
                outlined: true
                text: "Restore standard settings"
                onClicked: game.restoreDefaults()
            }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                color: Theme.textMuted
                text: {
                    // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
                    if (StatsStore.revision < 0)
                        return ""
                    return StatsStore.hasScores("zetamac")
                           ? "Personal best " + StatsStore.best("zetamac") + "  ·  "
                             + StatsStore.plays("zetamac") + " games played"
                           : "Standard settings match the original game: 120 s, (2–100) + (2–100), (2–12) × (2–100)."
                }
                wrapMode: Text.WordWrap
            }
        }

        // ---- Playing ----
        // Portrait: problem above a keypad that takes ~40% of the height.
        // Landscape (phones on their side, tablets): problem on the left, keypad on the right.
        Item {
            id: play
            readonly property bool wide: width > height * 1.2

            GridLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                columns: play.wide ? 2 : 1
                columnSpacing: 24
                rowSpacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 12

                    TimerBar {
                        Layout.fillWidth: true
                        timeLeft: game.timeLeft
                        total: game.durationSeconds
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Score"; color: Theme.textMuted }
                        Label { text: game.score; font.pixelSize: 22; font.bold: true; color: Theme.accent }
                        Item { Layout.fillWidth: true }
                        Button {
                            flat: true
                            text: "End"
                            onClicked: game.stop()
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 48

                        Label {
                            id: problemLabel
                            anchors.centerIn: parent
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: game.problem
                            font.pixelSize: Math.max(32, Math.min(64, parent.height * 0.45, play.width * 0.11))
                            font.bold: true
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 22
                            color: Theme.text

                            SequentialAnimation {
                                id: flash
                                ColorAnimation { target: problemLabel; property: "color"; to: Theme.accent; duration: 60 }
                                ColorAnimation { target: problemLabel; property: "color"; to: Theme.text; duration: 220 }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: Math.max(48, Math.min(64, play.height * 0.09))
                        radius: 12
                        color: Theme.surface
                        border.color: Theme.accent
                        border.width: 2
                        Label {
                            anchors.centerIn: parent
                            text: game.input === "" ? "Answer" : game.input
                            color: game.input === "" ? Theme.textMuted : Theme.text
                            font.pixelSize: Math.min(30, parent.height * 0.5)
                            font.bold: game.input !== ""
                        }
                    }
                }

                NumericKeypad {
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                    Layout.preferredHeight: play.wide ? -1 : Math.max(200, Math.min(320, play.height * 0.42))
                    Layout.alignment: Qt.AlignHCenter
                    rowSpacing: play.height < 420 ? 6 : 8
                    columnSpacing: rowSpacing
                    onKeyTapped: (key) => game.pressKey(key)
                }
            }
        }

        // ---- Results ----
        PageColumn {
            ResultHeader {
                label: "Score"
                value: game.score
                highlight: page.newBest
                caption: page.newBest ? "New personal best!"
                                      : (game.usingDefaults ? "Standard settings" : "Custom settings")
            }

            RowLayout {
                spacing: 10
                StatTile {
                    label: "Per minute"
                    value: (game.score / Math.max(1, game.elapsedSeconds) * 60).toFixed(1)
                }
                StatTile {
                    label: "Sec / problem"
                    value: game.score > 0 ? (game.elapsedSeconds / game.score).toFixed(2) : "—"
                }
                StatTile {
                    label: "Best"
                    value: StatsStore.revision >= 0 ? StatsStore.best("zetamac").toFixed(0) : ""
                }
            }

            SectionCard {
                title: "By operation"
                visible: game.breakdown.length > 0
                Repeater {
                    model: game.breakdown
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            Layout.preferredWidth: 22
                            text: modelData.op
                            color: Theme.accent
                            font.bold: true
                            font.pixelSize: 18
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.name
                            elide: Text.ElideRight
                        }
                        Label {
                            text: modelData.count + " solved"
                            color: Theme.textMuted
                        }
                        Label {
                            Layout.preferredWidth: 64
                            horizontalAlignment: Text.AlignRight
                            text: modelData.count > 0 ? modelData.avgSeconds.toFixed(2) + " s" : "—"
                            font.bold: true
                        }
                    }
                }
            }

            SectionCard {
                title: "Slowest problems"
                visible: game.slowest.length > 0
                Repeater {
                    model: game.slowest
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: modelData.text + " = " + modelData.answer
                            elide: Text.ElideRight
                        }
                        Label {
                            text: modelData.seconds.toFixed(1) + " s"
                            color: Theme.orange
                            font.bold: true
                        }
                    }
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores("zetamac", 30), color: Theme.accent }] : []
                }
            }

            AccentButton {
                text: "Play again"
                onClicked: page.begin()
            }
            AccentButton {
                outlined: true
                text: "Settings"
                onClicked: game.reset()
            }
        }
    }
}
