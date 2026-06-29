import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property string iconSource: ""
    property string title: ""
    property string eyebrow: ""
    property string body: ""

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 80, 520)
        spacing: 14

        Rectangle {
            Layout.preferredWidth: 54
            Layout.preferredHeight: 54
            radius: 10
            color: "#28262d"
            Layout.alignment: Qt.AlignHCenter
            Image {
                anchors.centerIn: parent
                width: 26
                height: 26
                source: root.iconSource
            }
        }

        Text {
            text: root.eyebrow
            color: "#d29a45"
            font.pixelSize: 11
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }

        Text {
            text: root.title
            color: "#f3f0e8"
            font.pixelSize: 28
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }

        Text {
            text: root.body
            color: "#aaa6b4"
            font.pixelSize: 13
            lineHeight: 1.25
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
    }
}
