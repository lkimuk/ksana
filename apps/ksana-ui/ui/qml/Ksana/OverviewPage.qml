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
    readonly property int accountCount: hasDatabaseController ? databaseController.accountCount : 0
    readonly property int databaseCount: hasDatabaseController ? databaseController.databaseCount : 0
    readonly property int keyCacheEntryCount: hasDecryptionController ? decryptionController.keyCacheEntryCount : 0
    readonly property int cachedKeyCount: hasDecryptionController ? decryptionController.cachedKeyCount : 0
    readonly property int scannedKeyCount: hasDecryptionController ? decryptionController.scannedKeyCount : 0
    readonly property int cacheMissCount: hasDecryptionController ? decryptionController.cacheMissCount : 0
    readonly property int decryptedCount: hasDecryptionController ? decryptionController.decryptedCount : 0
    readonly property int keyCandidateCount: cachedKeyCount + scannedKeyCount
    readonly property var accountIds: hasDatabaseController ? databaseController.accountIds : []
    readonly property var keyCacheSummaries: hasDecryptionController ? decryptionController.keyCacheSummaries : []
    readonly property string activeSourcePath: {
        if (!hasDatabaseController) {
            return ""
        }
        return databaseController.rootPath.length > 0 ? databaseController.rootPath : databaseController.defaultRootPath
    }
    readonly property string outputPath: {
        if (hasDecryptionController && decryptionController.outputDir.length > 0) {
            return decryptionController.outputDir
        }
        return applicationController.defaultOutputDirectory()
    }
    readonly property string keySourceText: {
        if (!hasDecryptionController) {
            return "unavailable"
        }
        if (decryptionController.busy) {
            return "checking"
        }
        if (scannedKeyCount > 0 && cachedKeyCount > 0) {
            return "cache + scan"
        }
        if (scannedKeyCount > 0) {
            return "process scan"
        }
        if (cachedKeyCount > 0) {
            return "cache"
        }
        if (hasDecryptedArtifacts && keyCacheEntryCount > 0) {
            return "existing sqlite + cache"
        }
        if (hasDecryptedArtifacts) {
            return "existing sqlite"
        }
        if (keyCacheEntryCount > 0) {
            return "cache available"
        }
        return "not resolved"
    }
    readonly property color keyAccent: {
        if (decryptionBusy) {
            return "#6fa8c9"
        }
        if (hasDecryptedArtifacts || keyCandidateCount > 0 || keyCacheEntryCount > 0) {
            return "#d29a45"
        }
        return "#7a7480"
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
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5

                Text {
                    text: "Overview"
                    color: "#f3f0e8"
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: root.databaseBusy ? "Scanning local WeChat data"
                          : root.decryptionBusy ? "Resolving keys and decrypting sqlite files"
                          : root.hasDecryptedArtifacts ? "Decrypted data is ready"
                          : root.keyCacheEntryCount > 0 ? "Key cache available, waiting for validation"
                          : root.hasDatabases ? "Databases discovered, key resolution pending"
                          : "Waiting for a database scan"
                    color: "#aaa6b4"
                    font.pixelSize: 13
                    Layout.fillWidth: true
                }
            }

            PrimaryButton {
                text: root.databaseBusy ? "Scanning" : "Scan"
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
                value: root.accountCount
                accent: "#6fa8c9"
            }

            StatTile {
                Layout.fillWidth: true
                label: "Databases"
                value: root.databaseCount
                accent: "#d29a45"
            }

            StatTile {
                Layout.fillWidth: true
                label: "Key source"
                valueText: root.keySourceText
                accent: root.keyAccent
            }

            StatTile {
                Layout.fillWidth: true
                label: "Decrypted"
                valueText: root.decryptedCount + " / " + (root.hasDecryptionController ? root.decryptionController.targetCount : 0)
                accent: root.hasDecryptedArtifacts ? "#d29a45" : "#7a7480"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            OverviewCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "Current state"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    anchors.topMargin: 54
                    spacing: 12

                    StateRow {
                        label: "Key"
                        value: root.hasDecryptionController
                               ? root.decryptionController.keyStatus === "Not started" && root.keyCacheEntryCount > 0
                                 ? "Cache available"
                                 : root.decryptionController.keyStatus
                               : "Unavailable"
                        detail: root.hasDecryptionController && root.decryptionController.keyStatus === "Not started"
                                && root.keyCacheEntryCount > 0
                                ? root.keyCacheEntryCount + " cached key(s); click Decrypt to validate against discovered databases"
                                : root.hasDecryptionController && root.decryptionController.keyDetail.length > 0
                                ? root.decryptionController.keyDetail
                                : "No key lookup has completed yet"
                        accent: root.keyAccent
                    }

                    StateRow {
                        label: "Cache"
                        value: root.cachedKeyCount > 0
                               ? root.cachedKeyCount + " verified"
                               : root.keyCacheEntryCount > 0
                                 ? root.keyCacheEntryCount + " cached"
                                 : "empty"
                        detail: root.cachedKeyCount > 0
                                ? root.decryptionController.keyCachePath
                                : root.keyCacheEntryCount > 0 && root.hasDecryptedArtifacts
                                  ? "cache exists; not re-validated because existing sqlite was reused"
                                  : root.hasDecryptionController ? root.decryptionController.keyCachePath : ""
                        accent: root.cachedKeyCount > 0 || root.keyCacheEntryCount > 0 ? "#d29a45" : "#6b6572"
                    }

                    StateRow {
                        label: "Scan"
                        value: root.scannedKeyCount + " verified"
                        detail: root.cacheMissCount > 0 ? root.cacheMissCount + " cache miss(es)" : "No unresolved cache miss recorded"
                        accent: root.scannedKeyCount > 0 ? "#6fa8c9" : "#6b6572"
                    }

                    StateRow {
                        label: "Database scan"
                        value: root.hasDatabaseController ? root.databaseController.status : "Unavailable"
                        detail: root.activeSourcePath.length > 0 ? root.activeSourcePath : "No source root selected"
                        accent: root.hasDatabases ? "#d29a45" : "#6b6572"
                    }

                    StateRow {
                        label: "Decryption"
                        value: root.hasDecryptionController ? root.decryptionController.status : "Unavailable"
                        detail: root.outputPath
                        accent: root.hasDecryptedArtifacts ? "#d29a45" : "#6b6572"
                    }

                    Item {
                        Layout.fillHeight: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        PrimaryButton {
                            text: root.decryptionBusy ? "Decrypting" : "Decrypt"
                            iconSource: "qrc:/icons/shield.svg"
                            enabled: root.hasDatabases && root.hasDecryptionController && !root.decryptionBusy
                            onClicked: {
                                root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
                            }
                        }

                        PrimaryButton {
                            text: "Messages"
                            iconSource: "qrc:/icons/message.svg"
                            secondary: true
                            enabled: root.hasDecryptedArtifacts
                            onClicked: root.openViewRequested("messages")
                        }
                    }
                }
            }

            OverviewCard {
                Layout.preferredWidth: 360
                Layout.fillHeight: true
                title: "Local profile"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    anchors.topMargin: 54
                    spacing: 14

                    SummaryBlock {
                        label: "Source root"
                        value: root.activeSourcePath.length > 0 ? root.activeSourcePath : "not resolved"
                    }

                    SummaryBlock {
                        label: "Output"
                        value: root.outputPath
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: "#34333b"
                    }

                    Text {
                        text: "Key cache"
                        color: "#f3f0e8"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }

                    Text {
                        text: root.keyCacheEntryCount > 0
                              ? root.keyCacheEntryCount + " cached key(s)"
                              : "No cached key loaded"
                        color: root.keyCacheEntryCount > 0 ? "#d29a45" : "#8c8995"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: root.keyCacheEntryCount > 0

                        Repeater {
                            model: root.keyCacheSummaries

                            delegate: Rectangle {
                                visible: index < 3
                                Layout.fillWidth: true
                                implicitHeight: 28
                                radius: 6
                                color: "#18181d"
                                border.color: "#34333b"

                                Text {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 9
                                    anchors.rightMargin: 9
                                    text: modelData
                                    color: "#ded9e6"
                                    font.family: "Consolas"
                                    font.pixelSize: 11
                                    elide: Text.ElideMiddle
                                }
                            }
                        }
                    }

                    Text {
                        visible: root.keyCacheEntryCount > 3
                        text: "+" + (root.keyCacheEntryCount - 3) + " more cached key(s)"
                        color: "#8c8995"
                        font.pixelSize: 11
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: "#34333b"
                    }

                    Text {
                        text: "Accounts"
                        color: "#f3f0e8"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: root.accountIds

                            delegate: Rectangle {
                                visible: index < 6
                                width: Math.min(accountText.implicitWidth + 22, 150)
                                height: 28
                                radius: 7
                                color: "#24242a"
                                border.color: "#3f3e47"

                                Text {
                                    id: accountText
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 11
                                    anchors.rightMargin: 11
                                    text: modelData
                                    color: "#ded9e6"
                                    font.pixelSize: 12
                                    elide: Text.ElideMiddle
                                }
                            }
                        }
                    }

                    Text {
                        visible: root.accountCount === 0
                        text: "No account discovered yet"
                        color: "#8c8995"
                        font.pixelSize: 12
                    }

                    Text {
                        visible: root.accountCount > 6
                        text: "+" + (root.accountCount - 6) + " more"
                        color: "#8c8995"
                        font.pixelSize: 12
                    }

                    Item {
                        Layout.fillHeight: true
                    }
                }
            }
        }
    }

    component OverviewCard: Rectangle {
        id: card

        property string title: ""

        radius: 8
        color: "#202024"
        border.color: "#3b3a42"

        Text {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.leftMargin: 18
            anchors.topMargin: 18
            text: card.title
            color: "#f3f0e8"
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }
    }

    component StateRow: Rectangle {
        id: row

        property string label: ""
        property string value: ""
        property string detail: ""
        property color accent: "#6b6572"

        Layout.fillWidth: true
        implicitHeight: 66
        radius: 7
        color: "#1b1b20"
        border.color: "#34333b"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 10

            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 34
                radius: 4
                color: row.accent
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: row.label
                    color: "#8c8995"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: row.value
                    color: "#f3f0e8"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Text {
                    text: row.detail
                    color: "#aaa6b4"
                    font.pixelSize: 11
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
            }
        }
    }

    component SummaryBlock: ColumnLayout {
        property string label: ""
        property string value: ""

        Layout.fillWidth: true
        spacing: 6

        Text {
            text: parent.label
            color: "#8c8995"
            font.pixelSize: 11
            font.weight: Font.DemiBold
            Layout.fillWidth: true
        }

        Text {
            text: parent.value
            color: "#f3f0e8"
            font.pixelSize: 12
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 3
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
}
