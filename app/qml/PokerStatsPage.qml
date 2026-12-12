import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Poker stats"
    background: Rectangle { color: Theme.background }

    readonly property var s: PokerData.revision >= 0 ? PokerData.summary() : ({})
    readonly property var hands: PokerData.revision >= 0 ? PokerData.recentHands(60) : []
    readonly property var gradeColors: [Theme.accent, Theme.accent, Theme.warning, Theme.orange, Theme.danger]

    function signed(v, d) { return (v > 0 ? "+" : v < 0 ? "−" : "") + Math.abs(v).toFixed(d) }

    Dialog {
        id: confirmReset
        anchors.centerIn: parent

        modal: true
        title: "Reset poker stats?"
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: { PokerData.resetProgress(); close() }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "Your results, coach grades, hand history and the bots' reads on you are erased. Drill scores are kept."
        }
    }

    PageColumn {
        anchors.fill: parent

        RowLayout {
            spacing: 8
            StatTile { label: "Hands"; value: page.s.hands }
            StatTile {
                label: "Won (bb)"
                value: page.signed(page.s.netBB || 0, 1)
                valueColor: (page.s.netBB || 0) >= 0 ? Theme.accent : Theme.danger
            }
            StatTile {
                label: "bb / 100"
                value: page.s.hands > 0 ? page.signed(page.s.bb100 || 0, 1) : "—"
            }
        }
        RowLayout {
            spacing: 8
            StatTile { label: "Decisions"; value: page.s.decisions }
            StatTile {
                label: "Accuracy"
                value: page.s.accuracy >= 0 ? Math.round(page.s.accuracy * 100) + "%" : "—"
                valueColor: Theme.blue
            }
            StatTile { label: "EV lost (bb)"; value: (page.s.evLossBB || 0).toFixed(1); valueColor: Theme.orange }
        }

        SectionCard {
            title: "Results over time"
            visible: (page.s.cumulative || []).length > 1
            LineChart {
                Layout.fillWidth: true
                series: [{ values: page.s.cumulative || [], color: Theme.accent }]
                referenceValue: 0
            }
        }

        SectionCard {
            title: "Coach grades"
            visible: page.s.decisions > 0
            Repeater {
                model: page.s.grades || []
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.preferredWidth: 90; text: modelData.label }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 8
                        radius: 4
                        color: Theme.surfaceHigh
                        Rectangle {
                            width: parent.width * modelData.count / Math.max(1, page.s.decisions)
                            height: parent.height
                            radius: 4
                            color: page.gradeColors[index]
                        }
                    }
                    Label { Layout.preferredWidth: 36; horizontalAlignment: Text.AlignRight; text: modelData.count; color: Theme.textMuted }
                }
            }
        }

        SectionCard {
            title: "Your leaks"
            visible: (page.s.leaks || []).length > 0
            Repeater {
                model: (page.s.leaks || []).slice(0, 6)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label { text: modelData.label + "  ×" + modelData.count; font.bold: true }
                    Label {
                        Layout.fillWidth: true
                        text: modelData.tip
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        SectionCard {
            title: "By position"
            visible: (page.s.positions || []).length > 0
            Repeater {
                model: page.s.positions || []
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.preferredWidth: 60; text: modelData.position; font.bold: true }
                    Label { Layout.fillWidth: true; text: modelData.hands + " hands · plays " + Math.round(modelData.vpip * 100) + "%"; color: Theme.textMuted }
                    Label {
                        text: page.signed(modelData.netBB, 1) + " bb"
                        color: modelData.netBB >= 0 ? Theme.accent : Theme.danger
                    }
                }
            }
        }

        SectionCard {
            title: "Recent hands"
            Label {
                visible: page.hands.length === 0
                text: "No hands played yet."
                color: Theme.textMuted
            }
            Repeater {
                model: page.hands
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: handRow.implicitHeight + 12
                    radius: 8
                    color: handArea.pressed ? Theme.surfaceHigh : "transparent"
                    RowLayout {
                        id: handRow
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 4
                        spacing: 8
                        Label { text: "#" + modelData.handNo; color: Theme.textMuted; font.pixelSize: 12; Layout.preferredWidth: 40 }
                        CardRow { cards: modelData.hole; cardWidth: 20 }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.gradeLabel || ""
                            color: modelData.grade >= 0 ? page.gradeColors[modelData.grade] : Theme.textMuted
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Label {
                            text: page.signed(modelData.netBB, 1) + " bb"
                            color: modelData.netBB > 0 ? Theme.accent : modelData.netBB < 0 ? Theme.danger : Theme.textMuted
                            font.bold: true
                        }
                    }
                    MouseArea {
                        id: handArea
                        anchors.fill: parent
                        onClicked: page.StackView.view.push(Qt.resolvedUrl("PokerHandPage.qml"),
                                                            { handIndex: modelData.index, title: "Hand #" + modelData.handNo })
                    }
                }
            }
        }

        AccentButton {
            outlined: true
            text: "Reset poker stats"
            onClicked: confirmReset.open()
        }
    }
}
