import QtQuick
import QtQuick.Controls

AbstractButton {
    id: control
    required property string glyph
    property string hint: ""
    property int size: 17
    property bool framed: false
    implicitWidth: 32
    implicitHeight: 32
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.name: hint
    ToolTip.text: hint
    ToolTip.delay: 450
    ToolTip.visible: hovered && hint !== ""
    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }
    background: Rectangle {
        color: control.down ? Theme.pressed : control.hovered ? Theme.hover : "transparent"
        border.width: control.visualFocus || control.framed ? 1 : 0
        border.color: control.visualFocus ? Theme.accent : Theme.line
        radius: 5
    }
    contentItem: Item {
        Glyph {
            anchors.centerIn: parent
            name: control.glyph
            size: control.size
            color: control.hovered || control.visualFocus ? Theme.accent : Theme.secondary
            opacity: control.enabled ? 1 : 0.45
        }
    }
}
