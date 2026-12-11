import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import QuantPrep

Page {
    id: page
    title: "Question"
    background: Rectangle { color: Theme.background }

    property string questionId: ""
    property bool revealed: false
    property bool hintShown: false
    property string checkResult: ""
    property bool penMode: false
    property int penColor: 0
    property string toast: ""
    readonly property var q: {
        // Compiled bindings drop a bare `X.revision` statement, so it is read in a condition.
        if (QuestionBank.revision < 0 || QuestionBank.count < 0)
            return ({})
        return QuestionBank.get(questionId)
    }
    readonly property bool exists: q.questionId !== undefined
    readonly property var photos: QuestionBank.revision >= 0 ? QuestionBank.photos(questionId) : []

    property Component headerActions: Row {
        ToolButton {
            visible: page.exists
            text: page.q.starred ? "★" : "☆"
            font.pixelSize: 22
            Material.foreground: page.q.starred ? Theme.warning : Theme.text
            onClicked: QuestionBank.setStarred(page.questionId, !page.q.starred)
            Accessible.name: page.q.starred ? "Unstar" : "Star"
        }
        ToolButton {
            visible: page.exists
            text: "✎"
            font.pixelSize: 20
            checkable: true
            checked: page.penMode
            onToggled: page.penMode = checked
            Accessible.name: "Highlighter"
        }
    }

    function handleBack() {
        if (penMode) {
            penMode = false
            return true
        }
        return false
    }

    function show(id) {
        if (id === "")
            return
        saveNote()
        questionId = id
        revealed = false
        hintShown = false
        checkResult = ""
        attempt.text = ""
        loadNote()
        flick.contentY = 0
    }

    function loadNote() {
        noteField.loading = true
        noteField.text = QuestionBank.note(questionId)
        noteField.loading = false
    }

    function saveNote() {
        if (noteTimer.running) {
            noteTimer.stop()
            QuestionBank.setNote(questionId, noteField.text)
        }
    }

    function copy(text) {
        QuestionBank.copyToClipboard(text)
        toast = "Copied"
        toastTimer.restart()
    }

    Component.onCompleted: loadNote()
    Component.onDestruction: saveNote()

    FileDialog {
        id: photoPicker
        title: "Add a photo"
        nameFilters: ["Images (*.jpg *.jpeg *.png *.heic *.webp *.gif *.bmp)"]
        // On iOS, starting in the Pictures folder opens the photo library.
        currentFolder: StandardPaths.standardLocations(StandardPaths.PicturesLocation)[0]
        onAccepted: {
            const problem = QuestionBank.addPhoto(page.questionId, selectedFile)
            page.toast = problem !== "" ? problem : "Photo added"
            toastTimer.restart()
        }
    }

    Timer {
        id: noteTimer
        interval: 600
        onTriggered: QuestionBank.setNote(page.questionId, noteField.text)
    }
    Timer {
        id: toastTimer
        interval: 1500
        onTriggered: page.toast = ""
    }

    Dialog {
        id: confirmDelete
        anchors.centerIn: parent

        modal: true
        title: "Delete question?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: {
            if (QuestionBank.removeQuestion(page.questionId))
                page.StackView.view.pop()
        }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: page.q.userAdded === true
                  ? "Your notes and highlights for it are deleted too. This cannot be undone."
                  : "Your notes and highlights for it are deleted too. Built-in questions can be "
                    + "brought back with “Restore deleted questions” in the Question Bank."
        }
    }

    PageColumn {
        id: flick
        anchors.fill: parent
        extraBottom: page.penMode ? penBar.height + 16 : 0

        Label {
            visible: !page.exists
            text: "This question no longer exists."
            color: Theme.textMuted
        }

        Flow {
            Layout.fillWidth: true
            visible: page.exists
            spacing: 8
            Label { text: page.q.category || ""; color: Theme.warning; font.bold: true }
            Label { visible: !!page.q.difficulty; text: "· " + page.q.difficulty; color: Theme.textMuted }
            Label { visible: !!page.q.source; text: "· " + page.q.source; color: Theme.textMuted }
            Label {
                visible: page.q.status === "solved" || page.q.status === "review"
                text: page.q.status === "solved" ? "· ✓ Solved" : "· ↻ To review"
                color: page.q.status === "solved" ? Theme.accent : Theme.orange
            }
        }

        SectionCard {
            visible: page.exists
            HighlightText {
                Layout.fillWidth: true
                text: page.q.question || ""
                spans: QuestionBank.revision >= 0 ? QuestionBank.highlights(page.questionId, "question") : []
                penMode: page.penMode
                penColor: page.penColor
                font.pixelSize: 18
                onPaint: (start, end, color) => QuestionBank.highlight(page.questionId, "question", start, end, color)
                onCopyRequested: (text) => page.copy(text)
            }
            Label {
                Layout.fillWidth: true
                visible: !!page.q.tags
                text: page.q.tags || ""
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: !page.penMode && page.q.highlightCount === 0
                text: "Tip: long-press a word and drag to highlight, or tap ✎ for the highlighter pen."
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        SectionCard {
            title: "Hint"
            visible: page.exists && !!page.q.hint && page.hintShown
            Label {
                Layout.fillWidth: true
                text: page.q.hint || ""
                wrapMode: Text.WordWrap
                color: Theme.text
            }
        }

        SectionCard {
            title: "Check your answer"
            visible: page.exists && !!page.q.answer && !page.revealed
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                TextField {
                    id: attempt
                    Layout.fillWidth: true
                    placeholderText: "e.g. 1/6, 0.167 or 16.7%"
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    onAccepted: checkButton.clicked()
                    onTextEdited: page.checkResult = ""
                }
                AccentButton {
                    id: checkButton
                    Layout.fillWidth: false
                    implicitWidth: 96
                    text: "Check"
                    fill: Theme.warning
                    enabled: attempt.text.trim() !== ""
                    onClicked: {
                        page.checkResult = QuestionBank.checkAnswer(page.questionId, attempt.text)
                        if (page.checkResult === "correct")
                            QuestionBank.setStatus(page.questionId, "solved")
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                visible: page.checkResult !== ""
                wrapMode: Text.WordWrap
                text: page.checkResult === "correct" ? "✓ Correct!"
                      : page.checkResult === "close" ? "≈ Close. Give the exact value or at least three significant figures."
                      : "✗ Not quite. Try again, take a hint or reveal the answer."
                color: page.checkResult === "correct" ? Theme.accent
                       : page.checkResult === "close" ? Theme.warning : Theme.danger
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.exists && !page.revealed
            spacing: 8
            AccentButton {
                visible: !!page.q.hint && !page.hintShown
                outlined: true
                text: "Hint"
                onClicked: page.hintShown = true
            }
            AccentButton {
                outlined: true
                text: page.q.answer ? "Reveal answer" : "Show solution"
                onClicked: page.revealed = true
            }
        }

        SectionCard {
            title: "Answer"
            visible: page.revealed && !!page.q.answer
            Label {
                Layout.fillWidth: true
                text: page.q.answer || ""
                wrapMode: Text.WordWrap
                font.pixelSize: 18
                font.bold: true
                color: Theme.accent
            }
        }

        SectionCard {
            title: "Solution"
            visible: page.revealed
            HighlightText {
                Layout.fillWidth: true
                visible: !!page.q.solution
                text: page.q.solution || ""
                spans: QuestionBank.revision >= 0 ? QuestionBank.highlights(page.questionId, "solution") : []
                penMode: page.penMode
                penColor: page.penColor
                font.pixelSize: 16
                onPaint: (start, end, color) => QuestionBank.highlight(page.questionId, "solution", start, end, color)
                onCopyRequested: (text) => page.copy(text)
            }
            Label {
                visible: !page.q.solution
                text: "No worked solution recorded."
                color: Theme.textMuted
            }
        }

        SectionCard {
            title: "My notes"
            visible: page.exists
            TextArea {
                id: noteField
                property bool loading: false
                Layout.fillWidth: true
                Layout.minimumHeight: 96
                wrapMode: TextEdit.Wrap
                placeholderText: "Working, key insight, follow-up questions…"
                onTextChanged: if (!loading) noteTimer.restart()
                onActiveFocusChanged: if (!activeFocus) page.saveNote()
            }
        }

        SectionCard {
            title: "Photos"
            visible: page.exists
            Label {
                Layout.fillWidth: true
                visible: page.photos.length === 0
                text: "Snap your working on paper, or save a picture of the answer."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Flow {
                Layout.fillWidth: true
                visible: page.photos.length > 0
                spacing: 8
                Repeater {
                    model: page.photos
                    Rectangle {
                        required property url modelData
                        width: 96
                        height: 96
                        radius: 10
                        color: Theme.surfaceHigh
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: parent.modelData
                            sourceSize.width: 192
                            sourceSize.height: 192
                            fillMode: Image.PreserveAspectCrop
                            autoTransform: true
                            asynchronous: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: page.StackView.view.push(Qt.resolvedUrl("PhotoViewerPage.qml"),
                                                                { questionId: page.questionId, source: parent.modelData })
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                AccentButton {
                    visible: QuestionBank.cameraSupported
                    outlined: true
                    implicitHeight: 44
                    font.pixelSize: 14
                    text: "Take photo"
                    onClicked: page.StackView.view.push(Qt.resolvedUrl("CameraPage.qml"), { questionId: page.questionId })
                }
                AccentButton {
                    outlined: true
                    implicitHeight: 44
                    font.pixelSize: 14
                    text: "Add from photos"
                    onClicked: photoPicker.open()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.exists
            spacing: 8
            AccentButton {
                text: page.q.status === "solved" ? "✓ Solved" : "Mark solved"
                fill: Theme.accent
                onClicked: QuestionBank.setStatus(page.questionId, page.q.status === "solved" ? "" : "solved")
            }
            AccentButton {
                text: page.q.status === "review" ? "↻ To review" : "Review later"
                fill: Theme.orange
                onClicked: QuestionBank.setStatus(page.questionId, page.q.status === "review" ? "" : "review")
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            AccentButton {
                outlined: true
                text: "Next"
                onClicked: page.show(QuestionBank.nextId(page.questionId))
            }
            AccentButton {
                outlined: true
                text: "Random"
                onClicked: page.show(QuestionBank.randomId(page.questionId))
            }
        }

        AccentButton {
            visible: page.exists && page.q.highlightCount > 0
            outlined: true
            text: "Clear highlights"
            onClicked: QuestionBank.clearHighlights(page.questionId)
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.exists
            spacing: 8
            AccentButton {
                visible: page.q.userAdded === true
                outlined: true
                text: "Edit"
                onClicked: page.StackView.view.push(Qt.resolvedUrl("QuestionEditPage.qml"),
                                                    { questionId: page.questionId })
            }
            AccentButton {
                outlined: true
                text: "Delete question"
                outlineTextColor: Theme.danger
                onClicked: confirmDelete.open()
            }
        }
    }

    // Highlighter pen palette, within thumb reach at the bottom of the screen.
    Rectangle {
        id: penBar
        visible: page.penMode
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        width: Math.min(parent.width - 24, penRow.implicitWidth + 24)
        height: 60
        radius: 30
        color: Theme.surfaceHigh
        border.color: Theme.border

        RowLayout {
            id: penRow
            anchors.centerIn: parent
            spacing: 6
            Repeater {
                model: Theme.highlightColors.length
                delegate: AbstractButton {
                    implicitWidth: 40
                    implicitHeight: 44
                    onClicked: page.penColor = index
                    Accessible.name: Theme.highlightNames[index] + " pen"
                    contentItem: Item {
                        Rectangle {
                            anchors.centerIn: parent
                            width: page.penColor === index ? 32 : 26
                            height: width
                            radius: width / 2
                            color: Theme.highlightColors[index]
                            border.width: page.penColor === index ? 3 : 0
                            border.color: Theme.text
                        }
                    }
                }
            }
            ToolButton {
                text: "Erase"
                font.pixelSize: 13
                checkable: true
                checked: page.penColor === -1
                onClicked: page.penColor = -1
            }
            ToolButton {
                text: "Done"
                font.pixelSize: 13
                font.bold: true
                onClicked: page.penMode = false
            }
        }
    }

    Rectangle {
        visible: page.toast !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: page.penMode ? 84 : 20
        width: toastLabel.implicitWidth + 32
        height: 36
        radius: 18
        color: Theme.surfaceHigh
        border.color: Theme.border
        Label {
            id: toastLabel
            anchors.centerIn: parent
            text: page.toast
        }
    }
}
