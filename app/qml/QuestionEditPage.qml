import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    property string questionId: ""
    readonly property bool editing: questionId !== ""
    property string error: ""

    title: editing ? "Edit question" : "Add question"
    background: PageBackground {}

    Component.onCompleted: {
        if (!editing)
            return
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
        if (page.error === "")
            page.StackView.view.pop()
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
