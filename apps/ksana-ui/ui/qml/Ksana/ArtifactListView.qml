import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: root

    property string emptyText: "No results yet"

    clip: true
    spacing: 6

    delegate: Rectangle {
        width: ListView.view.width
        height: 58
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
                Layout.preferredHeight: 32
                radius: 4
                color: model.level === "critical" ? "#d29a45"
                     : model.level === "high" ? "#b8775e"
                     : "#6fa8c9"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: model.kind + (model.detail.length > 0 ? " · " + model.detail : "")
                    color: "#f3f0e8"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Text {
                    text: model.path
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
                onClicked: applicationController.copyToClipboard(model.path)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.count === 0
        color: "transparent"
        border.width: 1
        border.color: "#34333b"
        radius: 8
        Text {
            anchors.centerIn: parent
            text: root.emptyText
            color: "#8c8995"
            font.pixelSize: 13
        }
    }
}
