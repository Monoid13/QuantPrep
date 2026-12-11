import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Full-screen view of one of a question's photos. Pinch or double-tap to zoom.
Page {
    id: page
    title: "Photo"
    background: Rectangle { color: "black" }

    property string questionId: ""
    property url source

    property Component headerActions: ToolButton {
        text: "Delete"
        onClicked: confirm.open()
    }

    Dialog {
        id: confirm
        anchors.centerIn: parent
        modal: true
        title: "Delete this photo?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: {
            QuestionBank.removePhoto(page.questionId, page.source)
            page.StackView.view.pop()
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: Math.max(width, photo.width * photo.scale)
        contentHeight: Math.max(height, photo.height * photo.scale)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Image {
            id: photo
            width: flick.width
            height: flick.height
            x: (flick.contentWidth - width) / 2
            y: (flick.contentHeight - height) / 2
            transformOrigin: Item.Center
            source: page.source
            fillMode: Image.PreserveAspectFit
            autoTransform: true
            asynchronous: true
            smooth: true
            mipmap: true
            Behavior on scale { NumberAnimation { duration: 150 } }
        }

        PinchArea {
            anchors.fill: parent
            pinch.target: photo
            pinch.minimumScale: 1
            pinch.maximumScale: 6
            MouseArea {
                anchors.fill: parent
                onDoubleClicked: photo.scale = photo.scale > 1.01 ? 1 : 2.5
                onWheel: (wheel) => photo.scale = Math.max(1, Math.min(6, photo.scale * (wheel.angleDelta.y > 0 ? 1.15 : 1 / 1.15)))
            }
        }
    }
}
