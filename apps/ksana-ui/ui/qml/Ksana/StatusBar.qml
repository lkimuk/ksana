import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string status: ""
    property string version: ""

    height: 28
    color: "#101012"
    border.color: "#2c2b32"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 7
            Layout.preferredHeight: 7
            radius: 4
            color: "#6fa8c9"
        }

        Text {
            text: root.status
            color: "#beb9c6"
            font.pixelSize: 11
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Text {
            text: "v" + root.version
            color: "#8c8794"
            font.pixelSize: 11
        }
    }
}
