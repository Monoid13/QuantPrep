import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Replay of one recorded hand: players, every action, and the coach's verdict on your decisions.
Page {
    id: page
    property int handIndex: 0
    background: PageBackground {}

    readonly property var h: PokerData.handRecord(handIndex)
    readonly property var gradeColors: [Theme.accent, Theme.accent, Theme.warning, Theme.orange, Theme.danger]

    PageColumn {
        anchors.fill: parent

        RowLayout {
            Layout.fillWidth: true
            Label { text: "Blinds " + (page.h.blinds || ""); color: Theme.textMuted }
            Item { Layout.fillWidth: true }
            Label {
                text: ((page.h.netBB || 0) >= 0 ? "+" : "") + (page.h.netBB || 0).toFixed(1) + " bb"
                color: (page.h.netBB || 0) >= 0 ? Theme.accent : Theme.danger
                font.bold: true
            }
        }

        SectionCard {
            title: "Board"
            CardRow { cards: page.h.board || []; slots: 5; cardWidth: 44 }
        }

        SectionCard {
            title: "Players"
            Repeater {
                model: page.h.players || []
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Label { Layout.preferredWidth: 44; text: modelData.position; color: Theme.textMuted; font.pixelSize: 12 }
                    CardRow { cards: modelData.hole.length ? modelData.hole : ["??", "??"]; cardWidth: 20 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: modelData.name + (modelData.profile ? " · " + modelData.profile : "")
                            font.bold: modelData.hero
                            elide: Text.ElideRight
                        }
                        Label { visible: !!modelData.handName; text: modelData.handName; font.pixelSize: 11; color: Theme.textMuted }
                    }
                    Label {
                        text: (modelData.netBB > 0 ? "+" : "") + modelData.netBB.toFixed(1)
                        color: modelData.netBB > 0 ? Theme.accent : modelData.netBB < 0 ? Theme.danger : Theme.textMuted
                    }
                }
            }
        }

        SectionCard {
            title: "Action"
            Repeater {
                model: page.h.steps || []
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    readonly property var d: modelData.decision || ({})
                    readonly property bool graded: d.gradeLabel !== undefined
                    Label {
                        Layout.fillWidth: true
                        text: modelData.label + "   (pot " + modelData.pot + ")"
                        font.bold: modelData.hero
                        color: modelData.hero ? Theme.text : Theme.textMuted
                        wrapMode: Text.WordWrap
                        font.pixelSize: 13
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        visible: parent.graded
                        implicitHeight: dCol.implicitHeight + 14
                        radius: 8
                        color: Theme.surfaceHigh
                        border.color: parent.graded ? page.gradeColors[parent.d.grade] : Theme.border
                        ColumnLayout {
                            id: dCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 7
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: (parent.parent.parent.d.gradeLabel || "") + (parent.parent.parent.d.evLossBB > 0.05
                                      ? "  ·  best was " + parent.parent.parent.d.bestLabel + " (cost " + parent.parent.parent.d.evLossBB.toFixed(1) + " bb)" : "")
                                color: parent.parent.parent.graded ? page.gradeColors[parent.parent.parent.d.grade] : Theme.text
                                font.bold: true
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                            Repeater {
                                model: parent.parent.parent.d.lines || []
                                Label {
                                    Layout.fillWidth: true
                                    text: "• " + modelData
                                    font.pixelSize: 12
                                    color: Theme.textMuted
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
