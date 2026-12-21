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

    Rectangle { anchors.fill: parent; color: Theme.page }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                Text { text: "图片恢复"; color: Theme.ink; font.pixelSize: 20; font.weight: Font.DemiBold }
                Text { text: "本地图片资源与输出文件"; color: Theme.secondary; font.pixelSize: 12 }
            }
            PrimaryButton {
                text: "使用当前配置"
                glyph: "box"
                secondary: true
                enabled: root.imageRecoveryController !== null && root.imageRecoveryController !== undefined
                         && ((root.decryptionController !== null && root.decryptionController !== undefined
                              && root.decryptionController.hasDecryptedSqlites)
                             || (root.databaseController !== null && root.databaseController !== undefined
                                 && root.databaseController.databaseCount > 0))
                onClicked: root.useWorkflowInputs()
            }
            PrimaryButton {
                text: root.imageRecoveryController && root.imageRecoveryController.busy ? "处理中…" : "恢复图片"
                glyph: "picture"
                enabled: root.imageRecoveryController !== null && root.imageRecoveryController !== undefined
                         && !root.imageRecoveryController.busy
                onClicked: root.imageRecoveryController.recoverImages()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "message_resource.db.sqlite"; value: root.imageRecoveryController ? root.imageRecoveryController.messageResourceDbPath : ""; pickerMode: "file"; onValueEdited: function(value) { root.imageRecoveryController.messageResourceDbPath = value } }
            WorkflowField { label: "图片资源目录"; value: root.imageRecoveryController ? root.imageRecoveryController.attachRoot : ""; pickerMode: "folder"; onValueEdited: function(value) { root.imageRecoveryController.attachRoot = value } }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "输出目录"; value: root.imageRecoveryController ? root.imageRecoveryController.outputDir : ""; pickerMode: "folder"; onValueEdited: function(value) { root.imageRecoveryController.outputDir = value } }
            WorkflowField { label: "V2 AES 密钥"; secret: true; value: root.imageRecoveryController ? root.imageRecoveryController.v2AesKey : ""; placeholder: "16 位 ASCII 或 32 位十六进制"; onValueEdited: function(value) { root.imageRecoveryController.v2AesKey = value } }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14
            CheckBox {
                text: "自动查找 V2 密钥"
                checked: root.imageRecoveryController ? root.imageRecoveryController.autoFindV2Key : true
                onToggled: root.imageRecoveryController.autoFindV2Key = checked
            }
            Text { text: root.imageRecoveryController ? root.imageRecoveryController.status : ""; color: Theme.secondary; font.pixelSize: 12; Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            StatTile { Layout.fillWidth: true; label: "消息"; value: root.imageRecoveryController ? root.imageRecoveryController.messageCount : 0; accent: Theme.mark }
            StatTile { Layout.fillWidth: true; label: "已找到"; value: root.imageRecoveryController ? root.imageRecoveryController.foundCount : 0; accent: Theme.success }
            StatTile { Layout.fillWidth: true; label: "已恢复"; value: root.imageRecoveryController ? root.imageRecoveryController.decryptedCount : 0; accent: Theme.warning }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: Theme.panel
            border.color: Theme.line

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
                    color: Theme.field
                    border.color: Theme.line
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 34
                            radius: 4
                            color: model.status === "decrypted" ? Theme.success
                                 : model.status === "located" ? Theme.mark
                                 : Theme.muted
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: model.status + " · " + model.md5; color: Theme.ink; font.pixelSize: 12; font.weight: Font.DemiBold; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: model.outputPath.length > 0 ? model.outputPath : model.resourcePath; color: Theme.muted; font.pixelSize: 11; elide: Text.ElideMiddle; Layout.fillWidth: true }
                        }
                    }
                }
            }
        }
    }
}
