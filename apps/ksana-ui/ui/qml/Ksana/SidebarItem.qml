import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root

    property string iconSource: ""
    property bool active: false

    Layout.fillWidth: true
    implicitHeight: 36
    leftPadding: 10
    rightPadding: 10
    hoverEnabled: true

    background: Rectangle {
        radius: 7
        color: root.active ? "#29272f" : root.hovered ? "#222127" : "transparent"
        border.width: root.active ? 1 : 0
        border.color: "#4a4652"
    }

    contentItem: RowLayout {
        spacing: 9
        Image {
            source: root.iconSource
            sourceSize.width: 16
            sourceSize.height: 16
            Layout.preferredWidth: 16
            Layout.preferredHeight: 16
            Layout.alignment: Qt.AlignVCenter
        }
        Text {
            text: root.text
            color: root.active ? "#f4f0e8" : "#c3bfcb"
            font.pixelSize: 13
            elide: Text.ElideRight
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
        }
    }
}
