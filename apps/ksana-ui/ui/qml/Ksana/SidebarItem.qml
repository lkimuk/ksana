import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AbstractButton {
    id: control
    required property string glyph
    property bool active: false
    property bool collapsed: false
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    implicitHeight: 39
    padding: 0
    hoverEnabled: true
    ToolTip.text: text
    ToolTip.visible: collapsed && hovered
    ToolTip.delay: 350
    background: Rectangle {
        radius: 6
        color: control.active ? Theme.selected : control.down ? Theme.pressed : control.hovered ? Theme.hover : "transparent"
        border.width: control.visualFocus ? 1 : 0
        border.color: Theme.accent
    }
    contentItem: Item {
        Glyph {
            x: control.collapsed ? Math.round((parent.width - width) / 2) : 12
            anchors.verticalCenter: parent.verticalCenter
            size: 18
            name: control.glyph
            color: control.active ? Theme.accent : Theme.secondary
        }
        UiText {
            visible: !control.collapsed
            anchors.verticalCenter: parent.verticalCenter
            x: 43
            text: control.text
            color: control.active ? Theme.accent : Theme.ink
            font.weight: control.active ? Font.DemiBold : Font.Normal
        }
    }
}
