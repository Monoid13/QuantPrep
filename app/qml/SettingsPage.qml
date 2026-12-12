import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import QuantPrep

// App settings: how games behave, resetting one game's scores, backups and what the app is.
Page {
    id: page
    title: "Settings"
    background: PageBackground {}

    // Games that record scores, in launcher order.
    readonly property var scoredGames: GameCatalog.games.filter(g => g.statsKeys.length > 0)

    function playsOf(game) {
        return game.statsKeys.reduce((sum, key) => sum + StatsStore.plays(key), 0)
    }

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
        showBackupResult(result, "Saved to Files › On My iPhone › Toilet Trading: " + result.summary + ".")
    }

    FileDialog {
        id: exportDialog
        title: "Save backup"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["Toilet Trading backup (*.json)"]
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
        nameFilters: ["Toilet Trading backup (*.json)", "All files (*)"]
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
                    + (page.pendingImport.app ? " (Toilet Trading " + page.pendingImport.app + ")" : "") + ":\n"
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

    // Resets one game's scores.
    Dialog {
        id: confirmGameReset
        property var game: null
        anchors.centerIn: parent
        modal: true
        title: game ? "Reset " + game.name + "?" : ""
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: {
            if (game)
                game.statsKeys.forEach(k => StatsStore.clear(k))
            close()
        }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "Its best, average and score history are erased. Other games are kept."
                  + (confirmGameReset.game && confirmGameReset.game.key === "daily" ? " This also resets your streak." : "")
        }
    }

    PageColumn {
        id: body
        anchors.fill: parent

        SectionCard {
            title: "Games"
            Switch {
                Layout.fillWidth: true
                text: "Ask before leaving a round"
                checked: AppSettings.confirmQuit
                onToggled: AppSettings.confirmQuit = checked
            }
            Label {
                Layout.fillWidth: true
                text: "Back in the middle of a game asks first, so a stray swipe doesn't throw the round away."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
            Switch {
                Layout.fillWidth: true
                text: "Save wrong answers"
                checked: MistakeDeck.collecting
                onToggled: MistakeDeck.collecting = checked
            }
            Label {
                Layout.fillWidth: true
                text: "They come back in Review Mistakes after 1, 3 and 7 days."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
        }

        SectionCard {
            title: "Display"
            Switch {
                Layout.fillWidth: true
                text: "Reduce motion"
                checked: AppSettings.reduceMotion
                onToggled: AppSettings.reduceMotion = checked
            }
            Label {
                Layout.fillWidth: true
                text: "Pages switch instantly and scores show straight away, without transitions or count-ups."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
        }

        SectionCard {
            title: "Scores"
            spacing: 4
            Repeater {
                model: page.scoredGames
                RowLayout {
                    id: gameRow
                    required property var modelData
                    readonly property int played: StatsStore.revision >= 0 ? page.playsOf(modelData) : 0
                    Layout.fillWidth: true
                    Layout.minimumHeight: Theme.tapTarget
                    spacing: 12
                    AppIcon {
                        size: 32
                        glyph: gameRow.modelData.glyph
                        tint: gameRow.modelData.tint
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: gameRow.modelData.name
                            font.pixelSize: Theme.fontBody
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: gameRow.played === 0 ? "Not played yet"
                                  : gameRow.played + (gameRow.played === 1 ? " game played" : " games played")
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontLabel
                            elide: Text.ElideRight
                        }
                    }
                    AccentButton {
                        Layout.fillWidth: false
                        variant: "text"
                        fill: Theme.danger
                        font.pixelSize: Theme.fontBody
                        enabled: gameRow.played > 0
                        text: "Reset"
                        Accessible.name: "Reset " + gameRow.modelData.name
                        onClicked: {
                            confirmGameReset.game = gameRow.modelData
                            confirmGameReset.open()
                        }
                    }
                }
            }
        }

        SectionCard {
            title: "Data"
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
                    implicitHeight: Theme.tapTarget
                    font.pixelSize: 15
                    text: "Export backup"
                    onClicked: page.exportBackup()
                }
                AccentButton {
                    implicitHeight: Theme.tapTarget
                    font.pixelSize: 15
                    variant: "tonal"
                    text: "Import backup"
                    onClicked: importDialog.open()
                }
            }
            AccentButton {
                visible: Backup.canUndoImport
                implicitHeight: Theme.tapTarget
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
            AccentButton {
                implicitHeight: Theme.tapTarget
                font.pixelSize: 15
                outlined: true
                outlineTextColor: Theme.danger
                text: "Reset all statistics"
                onClicked: confirmReset.open()
            }
        }

        SectionCard {
            title: "About"
            RowLayout {
                Layout.fillWidth: true
                spacing: 14
                Image {
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    source: "qrc:/qt/qml/QuantPrep/icons/icon.png"
                    sourceSize.width: 96
                    sourceSize.height: 96
                    fillMode: Image.PreserveAspectFit
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: "Toilet Trading " + AppSettings.version
                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Your questions, scores and photos are stored only on this device. "
                              + "Back up in Data to move them."
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontBodySmall
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
