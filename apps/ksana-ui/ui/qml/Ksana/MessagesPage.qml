import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var messageController
    property var decryptionController

    function useDecryptedArtifacts() {
        if (!root.messageController || !root.decryptionController) {
            return
        }
        const messagePath = root.decryptionController.artifactPathForRole("message")
        const contactsPath = root.decryptionController.artifactPathForRole("contacts")
        const headImagesPath = root.decryptionController.artifactPathForRole("head-images")
        if (messagePath.length > 0) {
            root.messageController.messageDbPath = messagePath
        }
        if (contactsPath.length > 0) {
            root.messageController.contactsDbPath = contactsPath
        }
        if (headImagesPath.length > 0) {
            root.messageController.headImagesDbPath = headImagesPath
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
                Text { text: "Messages"; color: "#f3f0e8"; font.pixelSize: 24; font.weight: Font.DemiBold }
                Text { text: "Load decrypted message sqlite with optional contacts and avatars"; color: "#aaa6b4"; font.pixelSize: 12 }
            }
            PrimaryButton {
                text: "Use artifacts"
                iconSource: "qrc:/icons/archive.svg"
                secondary: true
                enabled: root.messageController !== null && root.messageController !== undefined
                         && root.decryptionController !== null && root.decryptionController !== undefined
                         && root.decryptionController.hasDecryptedSqlites
                onClicked: root.useDecryptedArtifacts()
            }
            PrimaryButton {
                text: root.messageController && root.messageController.busy ? "Loading" : "Load"
                iconSource: "qrc:/icons/message.svg"
                enabled: root.messageController !== null && root.messageController !== undefined && !root.messageController.busy
                onClicked: root.messageController.loadMessages()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "message_*.db.sqlite"; value: root.messageController ? root.messageController.messageDbPath : ""; pickerMode: "file"; onValueEdited: root.messageController.messageDbPath = value }
            WorkflowField { label: "contact.db.sqlite"; value: root.messageController ? root.messageController.contactsDbPath : ""; pickerMode: "file"; onValueEdited: root.messageController.contactsDbPath = value }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "head_image.db.sqlite"; value: root.messageController ? root.messageController.headImagesDbPath : ""; pickerMode: "file"; onValueEdited: root.messageController.headImagesDbPath = value }
            WorkflowField { label: "self username"; value: root.messageController ? root.messageController.selfUsername : ""; onValueEdited: root.messageController.selfUsername = value }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14
            CheckBox {
                text: "group only"
                checked: root.messageController ? root.messageController.groupOnly : true
                onToggled: root.messageController.groupOnly = checked
            }
            Text { text: "limit per table"; color: "#aaa6b4"; font.pixelSize: 12 }
            SpinBox {
                from: 1
                to: 10000
                value: root.messageController ? root.messageController.limitPerTable : 100
                onValueModified: root.messageController.limitPerTable = value
            }
            Item { Layout.fillWidth: true }
            Text {
                text: root.messageController ? root.messageController.status : ""
                color: "#aaa6b4"
                font.pixelSize: 12
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#202024"
            border.color: "#3b3a42"

            ListView {
                id: messageList
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                spacing: 6
                model: root.messageController ? root.messageController.messageModel : null

                delegate: Rectangle {
                    width: messageList.width
                    height: Math.max(64, contentText.implicitHeight + 36)
                    radius: 7
                    color: "#222127"
                    border.color: "#34323b"
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 4
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: model.kind; color: "#d29a45"; font.pixelSize: 11; font.weight: Font.DemiBold }
                            Text { text: model.displayName; color: "#f3f0e8"; font.pixelSize: 12; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: model.createTime; color: "#8c8794"; font.pixelSize: 11 }
                        }
                        Text {
                            id: contentText
                            text: model.content
                            color: "#cfcad8"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            maximumLineCount: 3
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }
}
