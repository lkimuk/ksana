import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string fileName: ""
    property string storageName: ""
    property string accountId: ""
    property string path: ""

    height: 58
    radius: 7
    color: rowMouse.containsMouse ? "#2a2930" : "#222127"
    border.color: rowMouse.containsMouse ? "#4a4652" : "#34323b"

    MouseArea {
        id: rowMouse
        anchors.fill: parent
        hoverEnabled: true
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            radius: 7
            color: "#2d2b34"
            Image {
                anchors.centerIn: parent
                width: 17
                height: 17
                source: "qrc:/icons/database.svg"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    text: root.fileName
                    color: "#f3f0e8"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Rectangle {
                    Layout.preferredWidth: Math.max(54, storageLabel.implicitWidth + 18)
                    Layout.preferredHeight: 20
                    radius: 4
                    color: "#d29a45"

                    Text {
                        id: storageLabel
                        anchors.centerIn: parent
                        text: root.storageName
                        color: "#17130d"
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }
                }
            }

            Text {
                text: root.accountId + "  " + root.path
                color: "#96919f"
                font.pixelSize: 11
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
        }

        IconButton {
            iconSource: "qrc:/icons/archive.svg"
            ToolTip.text: "Copy path"
            ToolTip.visible: hovered
            onClicked: applicationController.copyToClipboard(root.path)
        }
    }
}
