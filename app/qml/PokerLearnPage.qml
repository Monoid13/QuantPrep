import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Learn poker"
    background: Rectangle { color: Theme.background }

    readonly property var chapters: PokerData.revision >= 0 ? PokerData.course() : []

    PageColumn {
        anchors.fill: parent
        Label {
            Layout.fillWidth: true
            text: chapters.filter(c => c.read).length + " of " + chapters.length + " chapters read"
            color: Theme.textMuted
        }
        Repeater {
            model: page.chapters
            GameCard {
                title: modelData.title
                glyph: modelData.read ? "✓" : String(index + 1)
                tint: modelData.read ? Theme.accent : Theme.warning
                subtitle: modelData.summary
                onClicked: page.StackView.view.push(Qt.resolvedUrl("PokerChapterPage.qml"),
                                                    { chapterIndex: index, title: modelData.title })
            }
        }
    }
}
