import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Plays the questions of a DrillRunner (the Daily Workout or a mistake review): a heading line, the order
// book when the question has one, the question, then five choices or a keypad. A right answer flashes and
// moves on; anything else shows the right answer and the working until Continue.
Item {
    id: drill
    property var runner
    // True while the last answer's verdict is on screen; input is ignored meanwhile.
    property bool revealing: false
    property string heading: ""
    property string scoreText: ""
    // Offers "Remove from deck" on the verdict (mistake review).
    property bool allowRemove: false
    signal removeRequested()

    onRevealingChanged: verdictText.contentY = 0

    readonly property bool wide: width > height * 1.2
    readonly property bool compact: height < 700
    // While revealing, the question just answered; otherwise the open one.
    readonly property var shown: revealing ? runner.last
                                           : ({ prompt: runner.prompt, section: runner.section, topic: runner.topic,
                                                kind: runner.kind, choices: runner.choices, book: runner.book })
    readonly property bool hasBook: shown.book !== undefined && shown.book.bids !== undefined
    readonly property bool isChoice: shown.kind === "choice"
    readonly property bool longChoices: {
        const list = shown.choices || []
        for (let i = 0; i < list.length; ++i)
            if (list[i].length > 14)
                return true
        return false
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    function proceed() {
        revealing = false
    }

    function choose(i) {
        if (!revealing && runner.running)
            runner.choose(i)
    }

    function skip() {
        if (!revealing && runner.running)
            runner.skip()
    }

    // For the page's Keys.onPressed; returns true when the key was used.
    function handleKey(event) {
        // Tab and Backtab are always taken during a run (Tab skips a question): left alone they move the focus
        // to the toolbar's back button, where the next Space would leave the run.
        if ((revealing || runner.running) && event.key === Qt.Key_Backtab)
            return true
        if (revealing) {
            if (event.key === Qt.Key_Tab)
                return true
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                proceed()
                return true
            }
            if (event.key === Qt.Key_Escape && runner.running) {
                runner.stop()
                return true
            }
            return false
        }
        if (!runner.running)
            return false
        if (event.key === Qt.Key_Escape) {
            runner.stop()
            return true
        }
        if (runner.kind === "choice") {
            if (event.key >= Qt.Key_1 && event.key <= Qt.Key_5)
                choose(event.key - Qt.Key_1)
            else if (event.key >= Qt.Key_A && event.key <= Qt.Key_E)
                choose(event.key - Qt.Key_A)
            else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Space)
                skip()
            else
                return false
            return true
        }
        const t = event.text
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            runner.pressKey(String(event.key - Qt.Key_0))
        else if (t === "." || t === ",")
            runner.pressKey(".")
        else if (t === "-" || t === "−")
            runner.pressKey("-")
        else if (event.key === Qt.Key_Backspace)
            runner.pressKey("back")
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            runner.submit()
        else if (event.key === Qt.Key_Tab)
            skip()
        else
            return false
        return true
    }

    Connections {
        target: drill.runner
        function onAnswered(grade) {
            if (grade === "correct") {
                feedbackFlash.color = Theme.accent
                flash.restart()
            } else {
                drill.revealing = true
            }
        }
    }

    GridLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.gutter
        anchors.rightMargin: Theme.gutter
        anchors.topMargin: 4
        anchors.bottomMargin: Theme.gutter
        columns: drill.wide ? 2 : 1
        columnSpacing: 24
        rowSpacing: drill.compact ? 8 : 12

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.maximumWidth: Theme.maxContentWidth
            Layout.alignment: Qt.AlignHCenter
            spacing: drill.compact ? 6 : 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Label {
                    Layout.fillWidth: true
                    text: drill.heading
                    color: Theme.textMuted
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                Label {
                    visible: drill.scoreText !== ""
                    text: drill.scoreText
                    color: Theme.accent
                    font.bold: true
                }
                Button {
                    flat: true
                    text: "End"
                    implicitHeight: 36
                    topInset: 0
                    bottomInset: 0
                    focusPolicy: Qt.NoFocus
                    enabled: drill.runner.running
                    onClicked: drill.runner.stop()
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 4
                radius: 2
                color: Theme.surfaceHigh
                Rectangle {
                    width: parent.width * (drill.runner.total > 0 ? drill.runner.index / drill.runner.total : 0)
                    height: parent.height
                    radius: 2
                    color: Theme.accent
                }
            }

            BookLadder {
                Layout.fillWidth: true
                visible: drill.hasBook
                snapshot: drill.hasBook ? drill.shown.book : ({})
                levels: drill.height < 600 ? 3 : 4
                rowHeight: drill.height < 450 ? 17 : drill.compact ? 20 : 24
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 60
                radius: Theme.radius
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 4
                    Label {
                        Layout.fillWidth: true
                        text: drill.shown.topic || ""
                        visible: text !== ""
                        color: Theme.warning
                        font.pixelSize: 11
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: drill.shown.prompt || ""
                        wrapMode: Text.WordWrap
                        font.pixelSize: drill.shown.prompt && drill.shown.prompt.length < 30
                                        ? Math.max(20, Math.min(32, drill.width * 0.065))
                                        : Math.max(15, Math.min(19, drill.width * 0.045))
                        font.bold: drill.shown.prompt !== undefined && drill.shown.prompt.length < 30
                        fontSizeMode: Text.Fit
                        minimumPixelSize: 13
                        color: Theme.text
                    }
                }
                // A tinted overlay flashes after a right answer.
                Rectangle {
                    id: feedbackFlash
                    anchors.fill: parent
                    radius: parent.radius
                    opacity: 0
                }
                SequentialAnimation {
                    id: flash
                    PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.3 }
                    PauseAnimation { duration: 120 }
                    NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                }
            }

            // Typed answers: what has been typed so far.
            Rectangle {
                Layout.fillWidth: true
                visible: !drill.isChoice && !drill.revealing
                implicitHeight: Math.max(44, Math.min(56, drill.height * 0.08))
                radius: 12
                color: Theme.surface
                border.color: Theme.accent
                border.width: 2
                Label {
                    anchors.centerIn: parent
                    text: drill.runner.input === "" ? (drill.runner.percent ? "Answer in %" : "Answer")
                                                    : drill.runner.input + (drill.runner.percent ? " %" : "")
                    color: drill.runner.input === "" ? Theme.textMuted : Theme.text
                    font.pixelSize: Math.min(26, parent.height * 0.5)
                    font.bold: drill.runner.input !== ""
                }
            }
        }

        // Inputs, or the verdict on the last answer, in the same space.
        Item {
            // Side by side, the inputs get a fixed share of the width; otherwise the question column takes
            // nearly all of it and squeezes the keypad.
            Layout.fillWidth: !drill.wide
            Layout.fillHeight: drill.wide
            Layout.preferredWidth: drill.wide ? Math.min(drill.width * 0.4, 420) : -1
            Layout.maximumWidth: drill.wide ? drill.width * 0.45 : Theme.maxContentWidth
            Layout.alignment: Qt.AlignHCenter
            // The verdict on a choice question gets more room than the short answers it replaces.
            Layout.preferredHeight: drill.wide ? -1
                                  : !drill.isChoice ? Math.max(210, Math.min(320, drill.height * 0.42))
                                  : drill.longChoices ? Math.max(250, Math.min(340, drill.height * 0.42))
                                  : drill.revealing ? Math.max(210, Math.min(300, drill.height * 0.36))
                                  : Math.max(150, Math.min(220, drill.height * 0.27))

            // Five choices and Skip: two to a row for short answers, one per row for long ones.
            GridLayout {
                anchors.fill: parent
                visible: drill.isChoice && !drill.revealing
                columns: drill.longChoices || drill.wide ? 1 : 2
                rowSpacing: drill.compact ? 6 : 8
                columnSpacing: 8

                Repeater {
                    model: drill.isChoice && !drill.revealing ? drill.shown.choices : []
                    AbstractButton {
                        id: choice
                        required property string modelData
                        required property int index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        Layout.minimumHeight: 36
                        focusPolicy: Qt.NoFocus
                        onClicked: drill.choose(index)
                        background: Rectangle {
                            radius: 12
                            color: choice.down ? Theme.border : Theme.surface
                            border.color: Theme.border
                        }
                        contentItem: RowLayout {
                            spacing: 8
                            Rectangle {
                                Layout.leftMargin: 8
                                implicitWidth: 26
                                implicitHeight: 26
                                radius: 13
                                color: Theme.tint(Theme.warning, 0.15)
                                Label {
                                    anchors.centerIn: parent
                                    text: "ABCDE"[choice.index]
                                    color: Theme.warning
                                    font.bold: true
                                    font.pixelSize: 13
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.rightMargin: 6
                                verticalAlignment: Text.AlignVCenter
                                text: choice.modelData
                                font.pixelSize: Math.max(14, Math.min(19, choice.height * 0.36))
                                font.bold: true
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 11
                                wrapMode: Text.WordWrap
                                color: Theme.text
                            }
                        }
                    }
                }

                AccentButton {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    Layout.minimumHeight: 36
                    implicitHeight: 36
                    outlined: true
                    font.pixelSize: 15
                    focusPolicy: Qt.NoFocus
                    text: "Skip"
                    onClicked: drill.skip()
                }
            }

            AnswerKeypad {
                anchors.fill: parent
                visible: !drill.isChoice && !drill.revealing
                rowSpacing: drill.height < 420 ? 6 : 8
                columnSpacing: rowSpacing
                onKeyTapped: (key) => { if (!drill.revealing) drill.runner.pressKey(key) }
                onSubmitted: { if (!drill.revealing) drill.runner.submit() }
                onSkipped: drill.skip()
            }

            // The verdict: the right answer, what was given and the working.
            Rectangle {
                anchors.fill: parent
                visible: drill.revealing
                radius: Theme.radius
                color: Theme.surface
                border.color: drill.gradeColor(drill.runner.last.grade)
                border.width: 2

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    Label {
                        Layout.fillWidth: true
                        text: drill.runner.last.grade === "close" ? "≈ Close"
                              : drill.runner.last.grade === "skipped" ? "Skipped" : "✕ Not quite"
                        color: drill.gradeColor(drill.runner.last.grade)
                        font.pixelSize: 16
                        font.bold: true
                    }
                    Flickable {
                        id: verdictText
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentWidth: width
                        contentHeight: verdictColumn.implicitHeight
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollIndicator.vertical: ScrollIndicator {}
                        ColumnLayout {
                            id: verdictColumn
                            width: verdictText.width
                            spacing: 4
                            Label {
                                Layout.fillWidth: true
                                text: "Answer: " + (drill.runner.last.answer || "")
                                color: Theme.accent
                                font.pixelSize: 16
                                font.bold: true
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: (drill.runner.last.given || "") !== ""
                                text: "You: " + (drill.runner.last.given || "")
                                color: drill.gradeColor(drill.runner.last.grade)
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: text !== ""
                                text: drill.runner.last.explanation || ""
                                color: Theme.textMuted
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        AccentButton {
                            visible: drill.allowRemove && (drill.runner.last.cardId || "") !== ""
                            implicitHeight: 44
                            outlined: true
                            font.pixelSize: 14
                            focusPolicy: Qt.NoFocus
                            text: "Remove from deck"
                            onClicked: drill.removeRequested()
                        }
                        AccentButton {
                            implicitHeight: 44
                            focusPolicy: Qt.NoFocus
                            text: "Continue"
                            onClicked: drill.proceed()
                        }
                    }
                }
            }
        }
    }
}
