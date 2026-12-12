import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// One chapter of the poker course. Blocks are headings, paragraphs, bullet lists, card examples,
// tips, worked examples, two-column rows, the hand rankings and links to drills.
Page {
    id: page
    property int chapterIndex: 0
    background: PageBackground {}

    readonly property var chapters: PokerData.course()
    readonly property var chapter: chapters[chapterIndex] || ({ blocks: [] })
    readonly property var drillKeys: ["preflop", "equity", "potodds", "outs", "showdown"]
    readonly property var rankings: [
        ["Royal flush", "As Ks Qs Js Ts", "A, K, Q, J, 10 all of the same suit. The best possible hand."],
        ["Straight flush", "9h 8h 7h 6h 5h", "Five cards in a row, all of the same suit."],
        ["Four of a kind", "Qc Qd Qh Qs 7d", "Four cards of the same rank."],
        ["Full house", "Ks Kh Kd 4c 4s", "Three of a kind plus a pair."],
        ["Flush", "Ad Jd 8d 6d 2d", "Any five cards of the same suit."],
        ["Straight", "Tc 9d 8h 7s 6c", "Five cards in a row, any suits. An ace can be high (A-K-Q-J-10) or low (5-4-3-2-A)."],
        ["Three of a kind", "7c 7d 7h Ks 2d", "Three cards of the same rank."],
        ["Two pair", "Js Jh 5d 5c Ah", "Two different pairs."],
        ["One pair", "As Ad Qc 8h 3s", "Two cards of the same rank."],
        ["High card", "Ah Jc 9d 6s 3c", "None of the above: your highest card plays."]
    ]

    function cardList(text) {
        return text.trim().split(/\s+/).filter(t => t.length > 0).map(t => t === "?" ? "??" : t)
    }

    PageColumn {
        id: flick
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: page.chapter.summary || ""
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }

        Repeater {
            model: page.chapter.blocks
            delegate: Loader {
                Layout.fillWidth: true
                readonly property var block: modelData
                sourceComponent: ({
                    heading: headingBlock, para: paraBlock, bullets: bulletsBlock, cards: cardsBlock,
                    tip: tipBlock, example: tipBlock, rows: rowsBlock, rankings: rankingsBlock, drill: drillBlock
                })[modelData.type] || paraBlock
            }
        }

        AccentButton {
            Layout.topMargin: 8
            text: page.chapterIndex + 1 < page.chapters.length ? "Mark read · next chapter" : "Mark read"
            onClicked: {
                PokerData.markChapterRead(page.chapter.key)
                if (page.chapterIndex + 1 < page.chapters.length) {
                    page.chapterIndex += 1
                    page.title = page.chapters[page.chapterIndex].title
                    flick.contentY = 0
                } else {
                    page.StackView.view.pop()
                }
            }
        }
    }

    Component {
        id: headingBlock
        Label {
            text: parent.block.a
            font.pixelSize: 18
            font.bold: true
            wrapMode: Text.WordWrap
            topPadding: 6
        }
    }
    Component {
        id: paraBlock
        Label {
            text: parent.block.a
            wrapMode: Text.WordWrap
            lineHeight: 1.15
        }
    }
    Component {
        id: bulletsBlock
        Column {
            spacing: 4
            Repeater {
                model: parent.parent.block.b.split("\n")
                Label {
                    width: parent.width
                    text: "•  " + modelData
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
    Component {
        id: cardsBlock
        Flow {
            spacing: 14
            Repeater {
                model: parent.parent.block.a.split("|")
                Column {
                    spacing: 4
                    readonly property int colon: modelData.indexOf(":")
                    Label {
                        visible: colon >= 0
                        text: colon >= 0 ? modelData.substring(0, colon) : ""
                        color: Theme.textMuted
                        font.pixelSize: 12
                    }
                    CardRow {
                        cards: page.cardList(colon >= 0 ? modelData.substring(colon + 1) : modelData)
                        cardWidth: 36
                    }
                }
            }
        }
    }
    Component {
        id: tipBlock
        Rectangle {
            readonly property bool example: parent.block.type === "example"
            implicitHeight: tipCol.implicitHeight + 20
            radius: 12
            color: Theme.surface
            border.color: example ? Theme.blue : Theme.warning
            Column {
                id: tipCol
                x: 12
                y: 10
                width: parent.width - 24
                spacing: 4
                Label {
                    width: parent.width
                    text: (parent.parent.example ? "Example: " : "Tip: ") + parent.parent.parent.block.a
                    color: parent.parent.example ? Theme.blue : Theme.warning
                    font.bold: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    width: parent.width
                    text: parent.parent.parent.block.b
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
    Component {
        id: rowsBlock
        Column {
            spacing: 6
            Repeater {
                model: parent.parent.block.b.split("\n")
                RowLayout {
                    width: parent.width
                    spacing: 10
                    readonly property var parts: modelData.split("|")
                    Label {
                        Layout.preferredWidth: Math.min(120, parent.width * 0.32)
                        Layout.alignment: Qt.AlignTop
                        text: parts[0]
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        text: parts.slice(1).join("|")
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
    Component {
        id: rankingsBlock
        Column {
            spacing: 10
            Repeater {
                model: page.rankings
                Column {
                    width: parent.width
                    spacing: 3
                    Label { text: (index + 1) + ". " + modelData[0]; font.bold: true }
                    CardRow { cards: page.cardList(modelData[1]); cardWidth: 30 }
                    Label {
                        width: parent.width
                        text: modelData[2]
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
    Component {
        id: drillBlock
        AccentButton {
            outlined: true
            text: "Practise: " + parent.block.b
            onClicked: page.StackView.view.push(Qt.resolvedUrl("PokerDrillPage.qml"),
                                                { kind: page.drillKeys[parseInt(parent.block.a)] || "preflop",
                                                  title: parent.block.b })
        }
    }
}
