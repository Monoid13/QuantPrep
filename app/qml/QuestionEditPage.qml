import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import QuantPrep

Page {
    id: page
    property string questionId: ""
    readonly property bool editing: questionId !== ""
    property string error: ""
    property string imageError: ""
    // The images shown in the form: [{ url, pending }]. Pending ones were picked here and wait in the
    // app's pending folder (QuestionBank.stagePhoto) until Save; the others are the question's saved photos.
    property var images: []
    // Saved photos removed in the form; they are deleted on Save, like any other change here.
    property var removedPhotos: []

    title: editing ? "Edit question" : "Add question"
    background: PageBackground {}

    // Copies a picked image into the app straight away (a picker's URL may stop working later).
    function addImage(source) {
        const result = QuestionBank.stagePhoto(source)
        page.imageError = result.error
        if (result.error === "")
            page.images = page.images.concat([{ url: result.url, pending: true }])
    }

    function removeImage(index) {
        const image = page.images[index]
        if (image.pending)
            QuestionBank.discardStagedPhoto(image.url)
        else
            page.removedPhotos = page.removedPhotos.concat([image.url])
        page.images = page.images.filter((_, i) => i !== index)
    }

    function takePhoto() {
        const camera = page.StackView.view.push(Qt.resolvedUrl("CameraPage.qml"), { questionId: "" })
        if (camera)
            camera.captured.connect(page.addImage)
    }

    // Leaving without saving drops the images picked here. After Save they have already moved out.
    Component.onDestruction: {
        for (const image of page.images)
            if (image.pending)
                QuestionBank.discardStagedPhoto(image.url)
    }

    Component.onCompleted: {
        if (!editing)
            return
        page.images = QuestionBank.photos(questionId).map(url => ({ url: url, pending: false }))
        const q = QuestionBank.get(questionId)
        questionField.text = q.question || ""
        answerField.text = q.answer || ""
        acceptField.text = q.accept || ""
        hintField.text = q.hint || ""
        solutionField.text = q.solution || ""
        categoryField.editText = q.category || ""
        difficultyField.currentIndex = Math.max(0, difficultyField.model.indexOf(q.difficulty))
        sourceField.text = q.source || ""
        tagsField.text = q.tags || ""
    }

    function save() {
        const fields = {
            question: questionField.text,
            answer: answerField.text,
            accept: acceptField.text,
            hint: hintField.text,
            solution: solutionField.text,
            category: categoryField.editText,
            difficulty: difficultyField.currentIndex > 0 ? difficultyField.currentText : "",
            source: sourceField.text,
            tags: tagsField.text
        }
        page.error = editing ? QuestionBank.updateQuestion(questionId, fields) : QuestionBank.addQuestion(fields)
        if (page.error !== "")
            return
        const id = editing ? questionId : QuestionBank.lastAddedId()
        for (const url of page.removedPhotos)
            QuestionBank.removePhoto(id, url)
        page.removedPhotos = []
        for (const image of page.images)
            if (image.pending)
                QuestionBank.addPhoto(id, image.url)
        page.StackView.view.pop()
    }

    FileDialog {
        id: imagePicker
        title: "Add an image"
        nameFilters: ["Images (*.jpg *.jpeg *.png *.heic *.webp *.gif *.bmp)"]
        // On iOS, starting in the Pictures folder opens the photo library.
        currentFolder: StandardPaths.standardLocations(StandardPaths.PicturesLocation)[0]
        onAccepted: page.addImage(selectedFile)
    }

    PageColumn {
        anchors.fill: parent
        spacing: 10

        Label { text: "Question *"; color: Theme.textMuted }
        TextArea {
            id: questionField
            Layout.fillWidth: true
            Layout.minimumHeight: 110
            wrapMode: TextEdit.Wrap
            placeholderText: "e.g. You roll two dice. What is the probability the sum is 7?"
        }

        Label { text: "Answer"; color: Theme.textMuted }
        TextField {
            id: answerField
            Layout.fillWidth: true
            placeholderText: "e.g. 1/6. Numbers match by value: 1/6, 2/12 and 0.167 all count"
        }

        Label { text: "Also accept (separate with ;)"; color: Theme.textMuted }
        TextField {
            id: acceptField
            Layout.fillWidth: true
            placeholderText: "e.g. 5 cents; five cents"
        }

        Label { text: "Hint"; color: Theme.textMuted }
        TextField {
            id: hintField
            Layout.fillWidth: true
            placeholderText: "A nudge shown on request"
        }

        Label { text: "Solution"; color: Theme.textMuted }
        TextArea {
            id: solutionField
            Layout.fillWidth: true
            Layout.minimumHeight: 110
            wrapMode: TextEdit.Wrap
            placeholderText: "Worked solution shown after revealing the answer"
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            ColumnLayout {
                Layout.fillWidth: true
                Label { text: "Category"; color: Theme.textMuted }
                ComboBox {
                    id: categoryField
                    Layout.fillWidth: true
                    editable: true
                    model: {
                        const defaults = ["Probability", "Brainteasers", "Expected Value", "Mental Maths",
                                          "Statistics", "Combinatorics", "Market Making", "Finance", "Coding"]
                        const extra = QuestionBank.categories.filter(c => defaults.indexOf(c) < 0)
                        return defaults.concat(extra)
                    }
                }
            }
            ColumnLayout {
                Label { text: "Difficulty"; color: Theme.textMuted }
                ComboBox {
                    id: difficultyField
                    model: ["—", "Easy", "Medium", "Hard"]
                }
            }
        }

        Label { text: "Firm / source"; color: Theme.textMuted }
        TextField {
            id: sourceField
            Layout.fillWidth: true
            placeholderText: "e.g. Optiver, SIG, Jane Street, Green Book"
        }

        Label { text: "Tags (comma separated)"; color: Theme.textMuted }
        TextField {
            id: tagsField
            Layout.fillWidth: true
            placeholderText: "dice, conditional probability"
        }

        Label { text: "Images"; color: Theme.textMuted }
        Label {
            Layout.fillWidth: true
            visible: page.images.length === 0
            text: "A diagram, a screenshot of the question or a photo of the answer."
            color: Theme.textMuted
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
        Flow {
            Layout.fillWidth: true
            visible: page.images.length > 0
            spacing: 8
            Repeater {
                model: page.images
                Rectangle {
                    id: thumb
                    required property var modelData
                    required property int index
                    width: 96
                    height: 96
                    radius: 10
                    color: Theme.surfaceHigh
                    border.color: Theme.border
                    clip: true
                    Image {
                        anchors.fill: parent
                        anchors.margins: 1
                        source: thumb.modelData.url
                        sourceSize.width: 192
                        sourceSize.height: 192
                        fillMode: Image.PreserveAspectCrop
                        autoTransform: true
                        asynchronous: true
                    }
                    AbstractButton {
                        anchors.top: parent.top
                        anchors.right: parent.right
                        width: 40
                        height: 40
                        onClicked: page.removeImage(thumb.index)
                        Accessible.name: "Remove image"
                        contentItem: Item {
                            Rectangle {
                                anchors.centerIn: parent
                                width: 26
                                height: 26
                                radius: 13
                                color: Theme.surface
                                border.color: Theme.border
                                Label {
                                    anchors.centerIn: parent
                                    text: "✕"
                                    font.pixelSize: 13
                                    color: Theme.text
                                }
                            }
                        }
                    }
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: page.imageError !== ""
            text: page.imageError
            color: Theme.danger
            wrapMode: Text.WordWrap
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
                onClicked: page.takePhoto()
            }
            AccentButton {
                outlined: true
                implicitHeight: 44
                font.pixelSize: 14
                text: "Add image"
                onClicked: imagePicker.open()
            }
        }

        Label {
            Layout.fillWidth: true
            visible: page.error !== ""
            text: page.error
            color: Theme.danger
            wrapMode: Text.WordWrap
        }

        AccentButton {
            Layout.topMargin: 6
            text: page.editing ? "Save changes" : "Add to bank"
            fill: Theme.warning
            enabled: questionField.text.trim() !== ""
            onClicked: page.save()
        }
    }
}
