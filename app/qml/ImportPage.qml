import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    title: "Import & export"
    background: PageBackground {}

    property string message: ""

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textMuted
            text: "Paste a JSON object with a \"questions\" array (or a bare array). Only \"question\" is "
                  + "required; \"category\", \"difficulty\", \"source\", \"answer\", \"accept\", "
                  + "\"value\", \"hint\", \"solution\", \"tags\" and \"id\" are optional. Duplicates are skipped."
        }

        TextArea {
            id: input
            Layout.fillWidth: true
            Layout.minimumHeight: 220
            wrapMode: TextEdit.WrapAnywhere
            font.family: "monospace"
            font.pixelSize: 13
            placeholderText: '{ "questions": [ { "question": "...", "answer": "..." } ] }'
        }

        RowLayout {
            spacing: 8
            AccentButton {
                outlined: true
                text: "Paste"
                onClicked: input.text = QuestionBank.clipboardText()
            }
            AccentButton {
                text: "Import"
                fill: Theme.warning
                enabled: input.text.trim() !== ""
                onClicked: {
                    page.message = QuestionBank.importJson(input.text)
                    if (page.message.indexOf("Imported") === 0)
                        input.text = ""
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: page.message !== ""
            text: page.message
            wrapMode: Text.WordWrap
            color: page.message.indexOf("Imported") === 0 ? Theme.accent : Theme.danger
        }

        SectionCard {
            title: "Back up"
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: 13
                text: "Copy every question you have added on this device as JSON, for example to paste "
                      + "into app/data/questions.json or onto another phone."
            }
            AccentButton {
                outlined: true
                text: "Copy my questions"
                onClicked: {
                    QuestionBank.copyToClipboard(QuestionBank.exportJson(true))
                    page.message = "Copied to clipboard."
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.WrapAnywhere
                color: Theme.textMuted
                font.pixelSize: 11
                text: "Stored at " + QuestionBank.storagePath()
            }
        }
    }
}
