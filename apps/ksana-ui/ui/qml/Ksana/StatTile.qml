import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string label: ""
    property int value: 0
    property string valueText: ""
    property color accent: "#6fa8c9"

    implicitHeight: 96
    radius: 8
    color: "#202024"
    border.color: "#3b3a42"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 4
            radius: 2
            color: root.accent
        }

        Text {
            text: root.valueText.length > 0 ? root.valueText : root.value
            color: "#f3f0e8"
            font.pixelSize: root.valueText.length > 0 ? 15 : 24
            font.weight: Font.DemiBold
            elide: Text.ElideMiddle
            Layout.fillWidth: true
        }

        Text {
            text: root.label
            color: "#aaa6b4"
            font.pixelSize: 12
        }
    }
}
