import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var imageRecoveryController
    property var databaseController
    property var decryptionController

    function useWorkflowInputs() {
        if (!root.imageRecoveryController) {
            return
        }
        if (root.decryptionController) {
            const resourcePath = root.decryptionController.artifactPathForRole("message-resource")
            if (resourcePath.length > 0) {
                root.imageRecoveryController.messageResourceDbPath = resourcePath
            }
        }
        if (root.databaseController) {
            const attachRoot = root.databaseController.attachRootForRole("message-resource")
            if (attachRoot.length > 0) {
                root.imageRecoveryController.attachRoot = attachRoot
            }
        }
    }

    Rectangle { anchors.fill: parent; color: "#141416" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                Text { text: "Images"; color: "#f3f0e8"; font.pixelSize: 24; font.weight: Font.DemiBold }
                Text { text: "Locate attach resources and decrypt DAT images"; color: "#aaa6b4"; font.pixelSize: 12 }
            }
            PrimaryButton {
                text: "Use workflow"
                iconSource: "qrc:/icons/archive.svg"
                secondary: true
                enabled: root.imageRecoveryController !== null && root.imageRecoveryController !== undefined
                         && ((root.decryptionController !== null && root.decryptionController !== undefined
                              && root.decryptionController.hasDecryptedSqlites)
                             || (root.databaseController !== null && root.databaseController !== undefined
                                 && root.databaseController.databaseCount > 0))
                onClicked: root.useWorkflowInputs()
            }
            PrimaryButton {
                text: root.imageRecoveryController && root.imageRecoveryController.busy ? "Recovering" : "Recover"
                iconSource: "qrc:/icons/image.svg"
                enabled: root.imageRecoveryController !== null && root.imageRecoveryController !== undefined
                         && !root.imageRecoveryController.busy
                onClicked: root.imageRecoveryController.recoverImages()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "message_resource.db.sqlite"; value: root.imageRecoveryController ? root.imageRecoveryController.messageResourceDbPath : ""; pickerMode: "file"; onValueEdited: function(value) { root.imageRecoveryController.messageResourceDbPath = value } }
            WorkflowField { label: "msg/attach root"; value: root.imageRecoveryController ? root.imageRecoveryController.attachRoot : ""; pickerMode: "folder"; onValueEdited: function(value) { root.imageRecoveryController.attachRoot = value } }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "output directory"; value: root.imageRecoveryController ? root.imageRecoveryController.outputDir : ""; pickerMode: "folder"; onValueEdited: function(value) { root.imageRecoveryController.outputDir = value } }
            WorkflowField { label: "V2 AES key"; value: root.imageRecoveryController ? root.imageRecoveryController.v2AesKey : ""; placeholder: "16 ascii or 32 hex"; onValueEdited: function(value) { root.imageRecoveryController.v2AesKey = value } }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14
            CheckBox {
                text: "auto-find V2 key"
                checked: root.imageRecoveryController ? root.imageRecoveryController.autoFindV2Key : true
                onToggled: root.imageRecoveryController.autoFindV2Key = checked
            }
            Text { text: root.imageRecoveryController ? root.imageRecoveryController.status : ""; color: "#aaa6b4"; font.pixelSize: 12; Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            StatTile { Layout.fillWidth: true; label: "Messages"; value: root.imageRecoveryController ? root.imageRecoveryController.messageCount : 0; accent: "#6fa8c9" }
            StatTile { Layout.fillWidth: true; label: "Found"; value: root.imageRecoveryController ? root.imageRecoveryController.foundCount : 0; accent: "#d29a45" }
            StatTile { Layout.fillWidth: true; label: "Decrypted"; value: root.imageRecoveryController ? root.imageRecoveryController.decryptedCount : 0; accent: "#b8775e" }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#202024"
            border.color: "#3b3a42"

            ListView {
                id: imageList
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                spacing: 6
                model: root.imageRecoveryController ? root.imageRecoveryController.resultModel : null
                delegate: Rectangle {
                    width: imageList.width
                    height: 62
                    radius: 7
                    color: "#222127"
                    border.color: "#34323b"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 34
                            radius: 4
                            color: model.status === "decrypted" ? "#d29a45"
                                 : model.status === "located" ? "#6fa8c9"
                                 : "#5b5663"
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: model.status + " · " + model.md5; color: "#f3f0e8"; font.pixelSize: 12; font.weight: Font.DemiBold; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: model.outputPath.length > 0 ? model.outputPath : model.resourcePath; color: "#96919f"; font.pixelSize: 11; elide: Text.ElideMiddle; Layout.fillWidth: true }
                        }
                    }
                }
            }
        }
    }
}
