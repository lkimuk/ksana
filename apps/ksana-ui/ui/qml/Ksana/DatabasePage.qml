import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var databaseController

    signal chooseRootRequested()
    signal refreshRequested()

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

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
                    text: "Databases"
                    color: "#f3f0e8"
                    font.pixelSize: 24
                    font.weight: Font.DemiBold
                }
                Text {
                    text: databaseController !== null && databaseController !== undefined
                          && databaseController.rootPath.length > 0
                          ? databaseController.rootPath
                          : "Default xwechat_files location"
                    color: "#aaa6b4"
                    font.pixelSize: 12
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
            }

            PrimaryButton {
                text: "Refresh"
                iconSource: "qrc:/icons/refresh.svg"
                enabled: databaseController !== null && databaseController !== undefined
                         && !databaseController.busy
                onClicked: root.refreshRequested()
            }

            PrimaryButton {
                text: "Choose"
                iconSource: "qrc:/icons/folder-open.svg"
                secondary: true
                enabled: databaseController !== null && databaseController !== undefined
                         && !databaseController.busy
                onClicked: root.chooseRootRequested()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#202024"
            border.color: "#3b3a42"

            ListView {
                id: databaseList
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                spacing: 6
                model: databaseController ? databaseController.databaseModel : null

                delegate: DatabaseRow {
                    width: databaseList.width
                    fileName: model.fileName
                    storageName: model.storageName
                    accountId: model.accountId
                    path: model.path
                }

                Rectangle {
                    anchors.fill: parent
                    visible: !databaseController || databaseController.databaseCount === 0
                    color: "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: databaseController !== null && databaseController !== undefined
                              && databaseController.busy ? "Scanning" : "No databases loaded"
                        color: "#8c8995"
                        font.pixelSize: 13
                    }
                }
            }
        }
    }
}
