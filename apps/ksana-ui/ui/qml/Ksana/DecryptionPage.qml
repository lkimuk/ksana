import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var databaseController
    property var decryptionController
    readonly property bool hasAttemptedDecryption: decryptionController !== null
                                                  && decryptionController !== undefined
                                                  && decryptionController.targetCount > 0
    readonly property bool hasDecryptionFailure: hasAttemptedDecryption
                                                && !decryptionController.busy
                                                && decryptionController.decryptedCount === 0
                                                && decryptionController.status !== "Ready"

    Rectangle { anchors.fill: parent; color: "#141416" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text {
                    text: "Decrypt"
                    color: "#f3f0e8"
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "Snapshot, key discovery, cache validation and SQLCipher output"
                    color: "#aaa6b4"
                    font.pixelSize: 12
                }
            }

            PrimaryButton {
                text: root.decryptionController && root.decryptionController.busy ? "Running" : "Decrypt discovered"
                iconSource: "qrc:/icons/shield.svg"
                enabled: root.decryptionController !== null && root.decryptionController !== undefined
                         && root.databaseController !== null && root.databaseController !== undefined
                         && !root.decryptionController.busy
                         && root.databaseController.databaseCount > 0
                onClicked: root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            StatTile { Layout.fillWidth: true; label: "Targets"; value: root.decryptionController ? root.decryptionController.targetCount : 0; accent: "#6fa8c9" }
            StatTile { Layout.fillWidth: true; label: "Decrypted"; value: root.decryptionController ? root.decryptionController.decryptedCount : 0; accent: "#d29a45" }
            StatTile { Layout.fillWidth: true; label: "Discovered DBs"; value: root.databaseController ? root.databaseController.databaseCount : 0; accent: "#b8775e" }
        }

        WorkflowNotice {
            Layout.fillWidth: true
            visible: root.hasDecryptionFailure
            tone: "warning"
            title: root.decryptionController ? root.decryptionController.status : ""
            detail: "Only offline snapshots were created. Messages and Moments need decrypted sqlite artifacts; start WeChat and try again, or use a key cache that matches these databases."
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            Rectangle {
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                radius: 8
                color: "#202024"
                border.color: "#3b3a42"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12

                    WorkflowField {
                        label: "Output directory"
                        value: root.decryptionController ? root.decryptionController.outputDir : ""
                        pickerMode: "folder"
                        onValueEdited: function(value) { root.decryptionController.outputDir = value }
                    }

                    WorkflowField {
                        label: "Snapshot directory"
                        value: root.decryptionController ? root.decryptionController.snapshotDir : ""
                        pickerMode: "folder"
                        onValueEdited: function(value) { root.decryptionController.snapshotDir = value }
                    }

                    WorkflowField {
                        label: "Key cache path"
                        value: root.decryptionController ? root.decryptionController.keyCachePath : ""
                        pickerMode: "file"
                        nameFilters: ["Key cache (*.txt *.cache)", "All files (*)"]
                        onValueEdited: function(value) { root.decryptionController.keyCachePath = value }
                    }

                    Switch {
                        text: "snapshot-first"
                        checked: root.decryptionController ? root.decryptionController.snapshotFirst : false
                        onToggled: root.decryptionController.snapshotFirst = checked
                    }
                    Switch {
                        text: "use key cache"
                        checked: root.decryptionController ? root.decryptionController.useKeyCache : false
                        onToggled: root.decryptionController.useKeyCache = checked
                    }
                    Switch {
                        text: "save verified key cache"
                        checked: root.decryptionController ? root.decryptionController.saveKeyCache : false
                        onToggled: root.decryptionController.saveKeyCache = checked
                    }
                    Switch {
                        text: "no process scan"
                        checked: root.decryptionController ? root.decryptionController.noScan : false
                        onToggled: root.decryptionController.noScan = checked
                    }

                    Item { Layout.fillHeight: true }

                    Text {
                        text: root.decryptionController ? root.decryptionController.status : ""
                        color: "#aaa6b4"
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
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
                    Text {
                        text: "Artifacts"
                        color: "#f3f0e8"
                        font.pixelSize: 17
                        font.weight: Font.DemiBold
                    }
                    Text {
                        visible: root.decryptionController
                                 && root.decryptionController.targetCount > 0
                                 && !root.decryptionController.hasDecryptedSqlites
                        text: "Snapshots are safe input copies. Decrypted output appears here as sqlite."
                        color: "#aaa6b4"
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    ArtifactListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: root.decryptionController ? root.decryptionController.artifactModel : null
                        emptyText: "No decrypted artifacts yet"
                    }
                }
            }
        }
    }
}
