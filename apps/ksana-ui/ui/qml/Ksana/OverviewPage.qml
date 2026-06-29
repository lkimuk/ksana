import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var databaseController
    property var decryptionController
    readonly property bool hasDatabaseController: databaseController !== null && databaseController !== undefined
    readonly property bool hasDecryptionController: decryptionController !== null && decryptionController !== undefined
    readonly property bool databaseBusy: hasDatabaseController && databaseController.busy
    readonly property bool decryptionBusy: hasDecryptionController && decryptionController.busy
    readonly property bool hasDatabases: hasDatabaseController && databaseController.databaseCount > 0
    readonly property bool hasDecryptedArtifacts: hasDecryptionController && decryptionController.hasDecryptedSqlites
    readonly property string activeSourcePath: {
        if (!hasDatabaseController) {
            return ""
        }
        return databaseController.rootPath.length > 0 ? databaseController.rootPath : databaseController.defaultRootPath
    }

    signal discoverDefaultRequested()
    signal chooseRootRequested()
    signal openViewRequested(string view)

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 22

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: "Ksana"
                    color: "#f3f0e8"
                    font.pixelSize: 30
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: "Local WeChat database recovery and export workspace"
                    color: "#aaa6b4"
                    font.pixelSize: 13
                    Layout.fillWidth: true
                }
            }

            PrimaryButton {
                text: root.databaseBusy ? "Discovering" : "Discover"
                iconSource: "qrc:/icons/refresh.svg"
                enabled: root.hasDatabaseController && !root.databaseBusy
                onClicked: root.discoverDefaultRequested()
            }

            PrimaryButton {
                text: "Choose"
                iconSource: "qrc:/icons/folder-open.svg"
                secondary: true
                enabled: root.hasDatabaseController && !root.databaseBusy
                onClicked: root.chooseRootRequested()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            StatTile {
                Layout.fillWidth: true
                label: "Accounts"
                value: root.databaseController ? root.databaseController.accountCount : 0
                accent: "#6fa8c9"
            }
            StatTile {
                Layout.fillWidth: true
                label: "Databases"
                value: root.databaseController ? root.databaseController.databaseCount : 0
                accent: "#d29a45"
            }
            StatTile {
                Layout.fillWidth: true
                label: "Source"
                valueText: root.activeSourcePath.length > 0 ? root.activeSourcePath : "not resolved"
                accent: "#b8775e"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: "#202024"
                border.color: "#3b3a42"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 14

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Database Surface"
                            color: "#f3f0e8"
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                            Layout.fillWidth: true
                        }

                        Text {
                            text: root.hasDatabases ? root.databaseController.databaseCount + " files" : "empty"
                            color: root.hasDatabases ? "#d29a45" : "#8c8995"
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.databaseController ? root.databaseController.databaseModel : null
                        spacing: 6

                        delegate: DatabaseRow {
                            width: ListView.view.width
                            fileName: model.fileName
                            storageName: model.storageName
                            accountId: model.accountId
                            path: model.path
                        }

                        Rectangle {
                            anchors.fill: parent
                            visible: !root.hasDatabases
                            color: "transparent"
                            border.width: 1
                            border.color: "#34333b"
                            radius: 8

                            ColumnLayout {
                                anchors.centerIn: parent
                                width: parent.width - 48
                                spacing: 10

                                Text {
                                    text: root.databaseBusy ? "Scanning xwechat_files"
                                          : root.databaseController && root.databaseController.rootPath.length > 0
                                            ? "No databases found"
                                            : "No database scan yet"
                                    color: "#f3f0e8"
                                    font.pixelSize: 18
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignHCenter
                                    Layout.fillWidth: true
                                }

                                Text {
                                    text: root.activeSourcePath.length > 0 ? root.activeSourcePath : "Database controller unavailable"
                                    color: "#8c8995"
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }

                                RowLayout {
                                    Layout.alignment: Qt.AlignHCenter
                                    spacing: 8

                                    PrimaryButton {
                                        text: "Discover"
                                        iconSource: "qrc:/icons/refresh.svg"
                                        enabled: root.hasDatabaseController && !root.databaseBusy
                                        onClicked: root.discoverDefaultRequested()
                                    }

                                    PrimaryButton {
                                        text: "Choose"
                                        iconSource: "qrc:/icons/folder-open.svg"
                                        secondary: true
                                        enabled: root.hasDatabaseController && !root.databaseBusy
                                        onClicked: root.chooseRootRequested()
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 320
                Layout.fillHeight: true
                radius: 8
                color: "#222126"
                border.color: "#41404a"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 14

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Text {
                            text: "Workflow"
                            color: "#f3f0e8"
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                        }

                        Text {
                            text: root.databaseController
                                  ? root.databaseController.status + " · output " + applicationController.defaultOutputDirectory()
                                  : ""
                            color: "#a7a3af"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: root.databaseBusy ? "Discovering" : "Discover default"
                        iconSource: "qrc:/icons/refresh.svg"
                        enabled: root.hasDatabaseController && !root.databaseBusy
                        onClicked: root.discoverDefaultRequested()
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: "Choose xwechat_files"
                        iconSource: "qrc:/icons/folder-open.svg"
                        secondary: true
                        enabled: root.hasDatabaseController && !root.databaseBusy
                        onClicked: root.chooseRootRequested()
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: "#34333b"
                    }

                    Repeater {
                        model: [
                            {
                                "name": "Discover databases",
                                "state": root.databaseBusy ? "running" : root.hasDatabases ? "ready" : "waiting"
                            },
                            {
                                "name": "Decrypt sqlite",
                                "state": root.decryptionBusy ? "running" : root.hasDecryptedArtifacts ? "ready" : root.hasDatabases ? "ready" : "waiting"
                            },
                            {
                                "name": "Export messages",
                                "state": root.hasDecryptedArtifacts ? "ready" : "waiting"
                            },
                            {
                                "name": "Recover images",
                                "state": root.hasDatabases ? "ready" : "waiting"
                            }
                        ]

                        delegate: Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 34
                            radius: 7
                            color: "#1d1d22"
                            border.color: "#34333b"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 8

                                Rectangle {
                                    Layout.preferredWidth: 7
                                    Layout.preferredHeight: 7
                                    radius: 4
                                    color: modelData.state === "running" ? "#6fa8c9"
                                         : modelData.state === "ready" ? "#d29a45"
                                         : "#5d5864"
                                }

                                Text {
                                    text: modelData.name
                                    color: "#ded9e6"
                                    font.pixelSize: 12
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }

                                Text {
                                    text: modelData.state
                                    color: modelData.state === "waiting" ? "#8c8995" : "#f3f0e8"
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: "Open databases"
                        iconSource: "qrc:/icons/database.svg"
                        secondary: true
                        enabled: root.hasDatabases
                        onClicked: root.openViewRequested("databases")
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: root.decryptionBusy ? "Decrypting" : "Decrypt discovered"
                        iconSource: "qrc:/icons/shield.svg"
                        enabled: root.hasDatabases && root.hasDecryptionController && !root.decryptionBusy
                        onClicked: {
                            root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
                            root.openViewRequested("decrypt")
                        }
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: "Messages"
                        iconSource: "qrc:/icons/message.svg"
                        secondary: true
                        enabled: root.hasDecryptedArtifacts
                        onClicked: root.openViewRequested("messages")
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: "Moments"
                        iconSource: "qrc:/icons/moments.svg"
                        secondary: true
                        enabled: root.hasDecryptedArtifacts
                        onClicked: root.openViewRequested("moments")
                    }

                    PrimaryButton {
                        Layout.fillWidth: true
                        text: "Images"
                        iconSource: "qrc:/icons/image.svg"
                        secondary: true
                        enabled: root.hasDatabases
                        onClicked: root.openViewRequested("images")
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}
