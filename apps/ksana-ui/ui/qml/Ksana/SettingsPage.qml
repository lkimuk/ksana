import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var decryptionController
    property var messageController
    property var momentController
    property var imageRecoveryController

    Rectangle { anchors.fill: parent; color: "#141416" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        Text {
            text: "Settings"
            color: "#f3f0e8"
            font.pixelSize: 24
            font.weight: Font.DemiBold
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#202024"
            border.color: "#3b3a42"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12

                WorkflowField {
                    label: "decrypt output"
                    value: root.decryptionController ? root.decryptionController.outputDir : ""
                    pickerMode: "folder"
                    onValueEdited: function(value) { root.decryptionController.outputDir = value }
                }
                WorkflowField {
                    label: "snapshot output"
                    value: root.decryptionController ? root.decryptionController.snapshotDir : ""
                    pickerMode: "folder"
                    onValueEdited: function(value) { root.decryptionController.snapshotDir = value }
                }
                WorkflowField {
                    label: "avatar output"
                    value: root.messageController ? root.messageController.avatarOutputDir : ""
                    pickerMode: "folder"
                    onValueEdited: function(value) { root.messageController.avatarOutputDir = value }
                }
                WorkflowField {
                    label: "moment media output"
                    value: root.momentController ? root.momentController.mediaOutputDir : ""
                    pickerMode: "folder"
                    onValueEdited: function(value) { root.momentController.mediaOutputDir = value }
                }
                WorkflowField {
                    label: "image recovery output"
                    value: root.imageRecoveryController ? root.imageRecoveryController.outputDir : ""
                    pickerMode: "folder"
                    onValueEdited: function(value) { root.imageRecoveryController.outputDir = value }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }
}
