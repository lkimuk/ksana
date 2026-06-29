import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string activeView: "overview"
    signal viewRequested(string view)

    color: "#18181b"
    border.color: "#2c2b32"
    border.width: 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        ColumnLayout {
            spacing: 5
            Layout.fillWidth: true

            Text {
                text: "WORKSPACE"
                color: "#8d8997"
                font.pixelSize: 10
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }

            SidebarItem {
                text: "Overview"
                iconSource: "qrc:/icons/activity.svg"
                active: root.activeView === "overview"
                onClicked: root.viewRequested("overview")
            }
            SidebarItem {
                text: "Databases"
                iconSource: "qrc:/icons/database.svg"
                active: root.activeView === "databases"
                onClicked: root.viewRequested("databases")
            }
            SidebarItem {
                text: "Decrypt"
                iconSource: "qrc:/icons/shield.svg"
                active: root.activeView === "decrypt"
                onClicked: root.viewRequested("decrypt")
            }
        }

        ColumnLayout {
            spacing: 5
            Layout.fillWidth: true

            Text {
                text: "EXPORT"
                color: "#8d8997"
                font.pixelSize: 10
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }

            SidebarItem {
                text: "Messages"
                iconSource: "qrc:/icons/message.svg"
                active: root.activeView === "messages"
                onClicked: root.viewRequested("messages")
            }
            SidebarItem {
                text: "Moments"
                iconSource: "qrc:/icons/moments.svg"
                active: root.activeView === "moments"
                onClicked: root.viewRequested("moments")
            }
            SidebarItem {
                text: "Images"
                iconSource: "qrc:/icons/image.svg"
                active: root.activeView === "images"
                onClicked: root.viewRequested("images")
            }
        }

        Item {
            Layout.fillHeight: true
        }

        SidebarItem {
            text: "Settings"
            iconSource: "qrc:/icons/settings.svg"
            active: root.activeView === "settings"
            onClicked: root.viewRequested("settings")
        }
    }
}
