import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var databaseController
    readonly property bool hasController: databaseController !== null && databaseController !== undefined
    readonly property bool busy: hasController && databaseController.busy
    readonly property bool hasDatabases: hasController && databaseController.databaseCount > 0
    readonly property var accountSummaries: hasController ? databaseController.accountSummaries : []
    readonly property var storageSummaries: hasController ? databaseController.storageSummaries : []
    readonly property string sourcePath: {
        if (!hasController) {
            return ""
        }
        return databaseController.rootPath.length > 0 ? databaseController.rootPath : databaseController.defaultRootPath
    }

    signal chooseRootRequested()
    signal refreshRequested()

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 18

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Text {
                    text: "Databases"
                    color: "#f3f0e8"
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Text {
                    text: root.busy ? "Scanning local WeChat account folders"
                          : root.hasDatabases ? "Discovered data is grouped by account and usable feature"
                          : "No local database scan has completed yet"
                    color: "#aaa6b4"
                    font.pixelSize: 13
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }

            PrimaryButton {
                text: root.busy ? "Scanning" : "Refresh"
                iconSource: "qrc:/icons/refresh.svg"
                enabled: root.hasController && !root.busy
                onClicked: root.refreshRequested()
            }

            PrimaryButton {
                text: "Choose"
                iconSource: "qrc:/icons/folder-open.svg"
                secondary: true
                enabled: root.hasController && !root.busy
                onClicked: root.chooseRootRequested()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 54
            radius: 8
            color: "#1c1c20"
            border.color: "#34333b"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 14

                Text {
                    text: "Source"
                    color: "#8c8995"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    Layout.alignment: Qt.AlignVCenter
                }

                Text {
                    text: root.sourcePath.length > 0 ? root.sourcePath : "Default xwechat_files location"
                    color: "#ded9e6"
                    font.pixelSize: 12
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                }

                Rectangle {
                    Layout.preferredWidth: statusText.implicitWidth + 20
                    Layout.preferredHeight: 26
                    radius: 6
                    color: root.busy ? "#26313a" : root.hasDatabases ? "#332b1d" : "#24242a"
                    border.color: root.busy ? "#3c5f76" : root.hasDatabases ? "#6f5324" : "#3b3a42"

                    Text {
                        id: statusText
                        anchors.centerIn: parent
                        text: root.busy ? "Scanning" : root.hasDatabases ? "Ready" : "Idle"
                        color: root.busy ? "#9cc8df" : root.hasDatabases ? "#e2ad57" : "#aaa6b4"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            StatTile {
                Layout.fillWidth: true
                label: "Accounts"
                value: root.hasController ? root.databaseController.accountCount : 0
                accent: "#6fa8c9"
            }

            StatTile {
                Layout.fillWidth: true
                label: "Database files"
                value: root.hasController ? root.databaseController.databaseCount : 0
                accent: "#d29a45"
            }

            StatTile {
                Layout.fillWidth: true
                label: "Data groups"
                value: root.storageSummaries.length
                accent: "#8c7cc2"
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            EmptyStatePanel {
                visible: !root.hasDatabases
                title: root.busy ? "Scanning WeChat databases" : "No databases discovered"
                detail: root.busy
                        ? "Ksana is checking the selected xwechat_files folder."
                        : "Scan the default location or choose the folder that contains WeChat account data."
                actionText: root.busy ? "" : "Scan"
                actionIcon: "qrc:/icons/refresh.svg"
                actionEnabled: root.hasController && !root.busy
                onActionRequested: root.refreshRequested()
            }

            RowLayout {
                anchors.fill: parent
                visible: root.hasDatabases
                spacing: 18

                ColumnLayout {
                    Layout.preferredWidth: Math.min(420, parent.width * 0.42)
                    Layout.fillHeight: true
                    spacing: 12

                    SectionHeader {
                        title: "Accounts"
                        detail: root.accountSummaries.length + " profile(s)"
                    }

                    ScrollView {
                        id: accountScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true

                        ColumnLayout {
                            width: accountScroll.availableWidth
                            spacing: 10

                            Repeater {
                                model: root.accountSummaries

                                delegate: AccountSummaryRow {
                                    Layout.fillWidth: true
                                    accountId: modelData.displayId
                                    databaseCount: modelData.databaseCount
                                    storageCount: modelData.storageCount
                                    capabilities: modelData.capabilities
                                    accountRoot: modelData.accountRoot
                                }
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    SectionHeader {
                        title: "Data Coverage"
                        detail: root.databaseController.status
                    }

                    ScrollView {
                        id: storageScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true

                        ColumnLayout {
                            width: storageScroll.availableWidth
                            spacing: 8

                            Repeater {
                                model: root.storageSummaries

                                delegate: StorageSummaryRow {
                                    Layout.fillWidth: true
                                    displayName: modelData.displayName
                                    storageName: modelData.storageName
                                    description: modelData.description
                                    databaseCount: modelData.databaseCount
                                    accountCount: modelData.accountCount
                                    important: modelData.priority < 3
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    component SectionHeader: RowLayout {
        id: sectionHeader

        property string title: ""
        property string detail: ""

        Layout.fillWidth: true
        spacing: 10

        Text {
            text: sectionHeader.title
            color: "#f3f0e8"
            font.pixelSize: 17
            font.weight: Font.DemiBold
            Layout.fillWidth: true
        }

        Text {
            text: sectionHeader.detail
            color: "#8c8995"
            font.pixelSize: 12
            elide: Text.ElideMiddle
            horizontalAlignment: Text.AlignRight
            Layout.maximumWidth: 380
        }
    }

    component AccountSummaryRow: Rectangle {
        id: accountRow

        property string accountId: ""
        property int databaseCount: 0
        property int storageCount: 0
        property var capabilities: []
        property string accountRoot: ""

        implicitHeight: 112
        radius: 8
        color: "#202024"
        border.color: "#363540"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    radius: 8
                    color: "#2b2931"

                    Text {
                        anchors.centerIn: parent
                        text: accountRow.accountId.length > 0 ? accountRow.accountId.charAt(0).toUpperCase() : "?"
                        color: "#f3f0e8"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: accountRow.accountId.length > 0 ? accountRow.accountId : "Unknown account"
                        color: "#f3f0e8"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                    }

                    Text {
                        text: accountRow.databaseCount + " databases · " + accountRow.storageCount + " groups"
                        color: "#aaa6b4"
                        font.pixelSize: 12
                        Layout.fillWidth: true
                    }
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: 7

                Repeater {
                    model: accountRow.capabilities

                    delegate: Rectangle {
                        width: capabilityLabel.implicitWidth + 18
                        height: 24
                        radius: 6
                        color: "#2a251c"
                        border.color: "#5b4724"

                        Text {
                            id: capabilityLabel
                            anchors.centerIn: parent
                            text: modelData
                            color: "#e2ad57"
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }

            Text {
                text: accountRow.accountRoot
                color: "#777381"
                font.pixelSize: 11
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
        }
    }

    component StorageSummaryRow: Rectangle {
        id: storageRow

        property string displayName: ""
        property string storageName: ""
        property string description: ""
        property int databaseCount: 0
        property int accountCount: 0
        property bool important: false

        implicitHeight: 72
        radius: 8
        color: important ? "#222025" : "#1c1c20"
        border.color: important ? "#433a2d" : "#34333b"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 42
                radius: 4
                color: storageRow.important ? "#d29a45" : "#5f5a66"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        text: storageRow.displayName
                        color: "#f3f0e8"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Text {
                        text: storageRow.storageName
                        color: "#8c8995"
                        font.pixelSize: 11
                    }
                }

                Text {
                    text: storageRow.description
                    color: "#aaa6b4"
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            ColumnLayout {
                Layout.preferredWidth: 88
                spacing: 2

                Text {
                    text: storageRow.databaseCount
                    color: "#f3f0e8"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignRight
                    Layout.fillWidth: true
                }

                Text {
                    text: storageRow.accountCount + " account(s)"
                    color: "#8c8995"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignRight
                    Layout.fillWidth: true
                }
            }
        }
    }
}
