import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import QuantPrep

Page {
    id: page
    title: "Progress"
    background: Rectangle { color: Theme.background }

    readonly property bool hasZetamac: StatsStore.revision >= 0 && StatsStore.hasScores("zetamac")

    // ---- Back up & restore ----
    property string backupMessage: ""
    property bool backupFailed: false
    property var pendingImport: null   // { url, created, app, summary }

    function showBackupResult(result, doneText) {
        backupFailed = !result.ok
        backupMessage = result.ok ? doneText : result.error
    }

    function exportBackup() {
        if (Backup.saveDialogSupported) {
            exportDialog.open()
            return
        }
        const result = Backup.exportToDocuments()
        showBackupResult(result, "Saved to Files › On My iPhone › QuantPrep: " + result.summary + ".")
    }

    FileDialog {
        id: exportDialog
        title: "Save backup"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["QuantPrep backup (*.json)"]
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        selectedFile: currentFolder + "/" + Backup.suggestedFileName()
        onAccepted: {
            const result = Backup.exportTo(selectedFile)
            page.showBackupResult(result, "Backup saved: " + result.summary + ".")
        }
    }

    FileDialog {
        id: importDialog
        title: "Choose a backup"
        fileMode: FileDialog.OpenFile
        nameFilters: ["QuantPrep backup (*.json)", "All files (*)"]
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        onAccepted: {
            const info = Backup.inspect(selectedFile)
            if (!info.ok) {
                page.showBackupResult(info, "")
                return
            }
            page.pendingImport = { url: selectedFile, created: info.created, app: info.app, summary: info.summary }
            confirmImport.open()
        }
    }

    Dialog {
        id: confirmImport
        anchors.centerIn: parent
        modal: true
        title: "Restore this backup?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: {
            const result = Backup.importFrom(page.pendingImport.url)
            page.showBackupResult(result, "Restored: " + result.summary + ".")
            page.pendingImport = null
        }
        onRejected: page.pendingImport = null
        Label {
            width: Math.min(page.width - 96, 320)
            wrapMode: Text.WordWrap
            text: !page.pendingImport ? ""
                  : "Backup from " + (page.pendingImport.created || "an unknown date")
                    + (page.pendingImport.app ? " (QuantPrep " + page.pendingImport.app + ")" : "") + ":\n"
                    + page.pendingImport.summary + ".\n\n"
                    + "This replaces everything on this device: questions, notes, photos, scores and settings. "
                    + "A safety copy of your current data is kept, so you can undo it."
        }
    }

    Dialog {
        id: confirmUndo
        anchors.centerIn: parent
        modal: true
        title: "Undo the last import?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: page.showBackupResult(Backup.undoImport(), "Your data from before the import is back.")
        Label {
            width: Math.min(page.width - 96, 320)
            wrapMode: Text.WordWrap
            text: "This puts back exactly what you had before the last import, replacing what is there now."
        }
    }

    Dialog {
        id: confirmReset
        anchors.centerIn: parent

        modal: true
        title: "Reset statistics?"
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: {
            StatsStore.clear()
            QuestionBank.resetProgress()
            close()
        }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "All game scores, the daily streak and solved / review marks will be erased. "
                  + "Stars, notes, highlights and the mistake deck are kept."
        }
    }

    PageColumn {
        anchors.fill: parent

        SectionCard {
            id: dailyCard
            title: "Daily workout"
            readonly property var daily: StatsStore.revision >= 0 ? StatsStore.dailySummary(StatsStore.today) : ({})
            RowLayout {
                spacing: 8
                StatTile { label: "Current streak"; value: dailyCard.daily.streak; valueColor: Theme.accent }
                StatTile { label: "Best streak"; value: dailyCard.daily.bestStreak }
                StatTile { label: "Days"; value: dailyCard.daily.days }
            }
        }
        ScoreSection {
            title: "Daily workout scores"
            entries: [{ key: "daily", name: "", color: Theme.accent }]
            format: (v) => Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
            formatAverage: (v) => v.toFixed(1)
        }
        SectionCard {
            id: deckCard
            title: "Review deck"
            readonly property var deck: MistakeDeck.revision >= 0 ? MistakeDeck.summary(StatsStore.today) : ({})
            RowLayout {
                spacing: 8
                StatTile { label: "Due"; value: deckCard.deck.due; valueColor: Theme.warning }
                StatTile { label: "In deck"; value: deckCard.deck.active }
                StatTile { label: "Mastered"; value: deckCard.deck.retired; valueColor: Theme.accent }
            }
            AccentButton {
                implicitHeight: 44
                font.pixelSize: 15
                outlined: true
                text: "Open review"
                onClicked: page.StackView.view.push(Qt.resolvedUrl("ReviewPage.qml"))
            }
        }

        SectionCard {
            title: "Zetamac Arithmetic"

            Label {
                visible: !page.hasZetamac
                text: "No games played yet."
                color: Theme.textMuted
            }
            RowLayout {
                visible: page.hasZetamac
                spacing: 8
                StatTile {
                    label: "Best"
                    valueColor: Theme.accent
                    value: StatsStore.revision >= 0 ? StatsStore.best("zetamac").toFixed(0) : ""
                }
                StatTile {
                    label: "Avg (last 10)"
                    value: StatsStore.revision >= 0 ? StatsStore.average("zetamac", 10).toFixed(1) : ""
                }
                StatTile {
                    label: "Played"
                    value: StatsStore.revision >= 0 ? StatsStore.plays("zetamac") : ""
                }
            }
            LineChart {
                Layout.fillWidth: true
                implicitHeight: 120
                visible: page.hasZetamac
                series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores("zetamac", 30), color: Theme.accent }] : []
            }
        }

        ScoreSection {
            title: "80 in 8"
            entries: [{ key: "eighty", name: "Negative marking", color: Theme.accent },
                      { key: "eighty-nopenalty", name: "No penalty", color: Theme.blue }]
        }
        ScoreSection {
            title: "Number sequences"
            entries: [{ key: "sequences", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Probability & EV"
            entries: [{ key: "probability", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Market making (P&L)"
            entries: [{ key: "market", name: "", color: Theme.accent }]
            format: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(r % 1 === 0 ? 0 : 1) }
            formatAverage: (v) => { const r = Math.round(v * 10) / 10; return (r > 0 ? "+" : r < 0 ? "−" : "") + Math.abs(r).toFixed(1) }
        }
        ScoreSection {
            title: "Fermi markets"
            entries: [{ key: "fermi", name: "", color: Theme.blue }]
        }
        ScoreSection {
            title: "Order book"
            entries: [{ key: "orderbook", name: "", color: Theme.orange }]
        }
        ScoreSection {
            title: "ETF arbitrage (P&L)"
            entries: [{ key: "etf", name: "", color: Theme.blue }]
            format: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
            formatAverage: (v) => (Math.round(v) < 0 ? "−$" : "$") + Math.abs(Math.round(v))
        }
        ScoreSection {
            title: "Options basics"
            entries: [{ key: "options", name: "", color: Theme.warning }]
        }
        ScoreSection {
            title: "Balloon Risk"
            entries: [{ key: "balloons-hidden", name: "", color: Theme.accent }]
        }
        ScoreSection {
            title: "Edge & Sizing (Kelly efficiency)"
            entries: [{ key: "betting", name: "", color: Theme.accent }]
            format: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v)) + "%"
            formatAverage: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v)) + "%"
        }
        ScoreSection {
            title: "Memory"
            entries: [{ key: "memory-grid", name: "Grid", color: Theme.accent },
                      { key: "memory-digits", name: "Digit span", color: Theme.blue }]
        }
        ScoreSection {
            title: "Split Focus"
            entries: [{ key: "multitask", name: "", color: Theme.blue }]
            format: (v) => (Math.round(v) < 0 ? "−" : "") + Math.abs(Math.round(v))
            formatAverage: (v) => { const r = Math.round(v * 10) / 10; return (r < 0 ? "−" : "") + Math.abs(r).toFixed(1) }
        }

        SectionCard {
            title: "Question bank"
            RowLayout {
                spacing: 8
                StatTile { label: "Questions"; value: QuestionBank.totalCount }
                StatTile { label: "Solved"; value: QuestionBank.solvedCount; valueColor: Theme.accent }
                StatTile { label: "To review"; value: QuestionBank.reviewCount; valueColor: Theme.orange }
            }
            RowLayout {
                spacing: 8
                StatTile { label: "Starred"; value: QuestionBank.starredCount; valueColor: Theme.warning }
                StatTile { label: "Annotated"; value: QuestionBank.annotatedCount; valueColor: Theme.blue }
            }
            Repeater {
                model: QuestionBank.categories
                RowLayout {
                    Layout.fillWidth: true
                    readonly property var counts: {
                        // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
                        if (QuestionBank.revision < 0)
                            return ({})
                        return page.categoryCounts(modelData)
                    }
                    Label { Layout.fillWidth: true; text: modelData; elide: Text.ElideRight }
                    Label { text: counts.solved + " / " + counts.total; color: Theme.textMuted }
                    Rectangle {
                        Layout.preferredWidth: 80
                        implicitHeight: 6
                        radius: 3
                        color: Theme.surfaceHigh
                        Rectangle {
                            width: parent.width * (counts.total ? counts.solved / counts.total : 0)
                            height: parent.height
                            radius: 3
                            color: Theme.accent
                        }
                    }
                }
            }
        }

        SectionCard {
            title: "Back up & restore"
            Label {
                Layout.fillWidth: true
                text: "Save everything in one file: your questions, notes, highlights, solved and review marks, "
                      + "photos, game scores, the daily streak, the mistake deck, poker history and settings. "
                      + "Restore it after reinstalling, or on a new phone."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                AccentButton {
                    implicitHeight: 46
                    font.pixelSize: 15
                    text: "Export backup"
                    onClicked: page.exportBackup()
                }
                AccentButton {
                    implicitHeight: 46
                    font.pixelSize: 15
                    outlined: true
                    text: "Import backup"
                    onClicked: importDialog.open()
                }
            }
            AccentButton {
                visible: Backup.canUndoImport
                implicitHeight: 42
                font.pixelSize: 14
                outlined: true
                outlineTextColor: Theme.orange
                text: "Undo last import"
                onClicked: confirmUndo.open()
            }
            Label {
                Layout.fillWidth: true
                visible: page.backupMessage !== ""
                text: page.backupMessage
                color: page.backupFailed ? Theme.danger : Theme.accent
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }

        AccentButton {
            outlined: true
            text: "Reset statistics"
            onClicked: confirmReset.open()
        }
    }

    function categoryCounts(category) {
        return QuestionBank.categoryProgress(category)
    }
}
