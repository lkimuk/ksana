import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    property string detail: ""
    property string actionText: ""
    property string actionIcon: ""
    property bool actionEnabled: true

    signal actionRequested()

    anchors.fill: parent
    color: "transparent"
    border.width: 1
    border.color: "#34333b"
    radius: 8

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 56, 420)
        spacing: 10

        Text {
            text: root.title
            color: "#f3f0e8"
            font.pixelSize: 17
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Text {
            visible: root.detail.length > 0
            text: root.detail
            color: "#96919f"
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        PrimaryButton {
            visible: root.actionText.length > 0
            Layout.alignment: Qt.AlignHCenter
            text: root.actionText
            iconSource: root.actionIcon
            secondary: true
            enabled: root.actionEnabled
            onClicked: root.actionRequested()
        }
    }
}
