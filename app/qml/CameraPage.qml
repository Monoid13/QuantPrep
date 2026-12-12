import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import QtCore
import QuantPrep

// Takes a photo for a question (your working on paper, or a printed answer) with the device camera.
Page {
    id: page
    title: "Take photo"
    background: Rectangle { color: "black" }

    // The question the photo is for. Left empty (a question that is not saved yet), the page only
    // reports the photo with captured() and the opener keeps it until the question is saved.
    property string questionId: ""
    property string error: ""
    property bool saving: false

    signal captured(url file)

    CameraPermission {
        id: permission
        Component.onCompleted: if (status === Qt.PermissionStatus.Undetermined) request()
    }

    MediaDevices { id: devices }

    CaptureSession {
        camera: Camera {
            id: camera
            active: permission.status === Qt.PermissionStatus.Granted && devices.videoInputs.length > 0
            cameraDevice: {
                for (const d of devices.videoInputs)
                    if (d.position === CameraDevice.BackFace)
                        return d
                return devices.defaultVideoInput
            }
            onErrorOccurred: (code, message) => page.error = message
        }
        imageCapture: ImageCapture {
            id: capture
            onImageSaved: (requestId, path) => {
                // A local path as a file URL (Windows paths start with a drive letter, not a slash).
                const file = (path.startsWith("/") ? "file://" : "file:///") + path
                page.saving = false
                if (page.questionId === "") {
                    page.captured(file)
                    page.StackView.view.pop()
                    return
                }
                const problem = QuestionBank.addPhoto(page.questionId, file)
                if (problem !== "")
                    page.error = problem
                else
                    page.StackView.view.pop()
            }
            onErrorOccurred: (requestId, code, message) => {
                page.saving = false
                page.error = message
            }
        }
        videoOutput: preview
    }

    VideoOutput {
        id: preview
        anchors.fill: parent
        fillMode: VideoOutput.PreserveAspectFit
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 48
        visible: !camera.active || page.error !== ""
        spacing: 12
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            color: Theme.text
            text: page.error !== "" ? page.error
                  : permission.status === Qt.PermissionStatus.Denied
                    ? "Camera access is off for Toilet Trading. Turn it on in the phone's Settings, or add a photo from your library instead."
                  : devices.videoInputs.length === 0 ? "No camera found on this device."
                  : "Waiting for camera access…"
        }
        AccentButton {
            visible: permission.status === Qt.PermissionStatus.Undetermined
            text: "Allow camera"
            onClicked: permission.request()
        }
    }

    // Shutter
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28
        width: 76
        height: 76
        radius: 38
        visible: camera.active
        color: shutter.pressed ? Theme.textMuted : "white"
        border.color: Theme.background
        border.width: 4
        opacity: capture.readyForCapture && !page.saving ? 1 : 0.4
        MouseArea {
            id: shutter
            anchors.fill: parent
            enabled: capture.readyForCapture && !page.saving
            onClicked: {
                page.saving = true
                page.error = ""
                capture.captureToFile(QuestionBank.newCapturePath())
            }
        }
    }
}
