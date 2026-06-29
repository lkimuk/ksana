import QtQuick
import QtQuick.Controls

ToolButton {
    id: root

    property string iconSource: ""
    property color normalColor: "transparent"
    property color hoverColor: "#292830"
    property color pressColor: "#34323b"
    property color iconColor: "#f3f0e8"

    width: 36
    height: 32
    padding: 0
    hoverEnabled: true
    display: AbstractButton.IconOnly

    background: Rectangle {
        radius: 6
        color: root.down ? root.pressColor : root.hovered ? root.hoverColor : root.normalColor
    }

    contentItem: Item {
        Image {
            anchors.centerIn: parent
            width: 16
            height: 16
            source: root.iconSource
            sourceSize.width: 16
            sourceSize.height: 16
        }
    }
}
