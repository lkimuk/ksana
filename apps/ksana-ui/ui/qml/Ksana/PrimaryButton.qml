import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root

    property string iconSource: ""
    property bool secondary: false

    implicitHeight: 38
    leftPadding: iconSource.length > 0 ? 14 : 18
    rightPadding: 18
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true

    background: Rectangle {
        radius: 7
        color: {
            if (!root.enabled) {
                return secondary ? "#26252b" : "#5d4c33"
            }
            if (root.down) {
                return secondary ? "#33323a" : "#b98335"
            }
            if (root.hovered) {
                return secondary ? "#2b2b32" : "#e2ad57"
            }
            return secondary ? "#24242a" : "#d29a45"
        }
        border.width: secondary ? 1 : 0
        border.color: "#4a4852"
    }

    contentItem: RowLayout {
        spacing: 8
        Image {
            visible: root.iconSource.length > 0
            source: root.iconSource
            sourceSize.width: 15
            sourceSize.height: 15
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            Layout.alignment: Qt.AlignVCenter
        }
        Text {
            text: root.text
            color: root.secondary ? "#f2efe7" : "#17130d"
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            Layout.alignment: Qt.AlignVCenter
        }
    }
}
