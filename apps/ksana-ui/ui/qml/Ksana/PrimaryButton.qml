import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

AbstractButton {
    id: button
    property string glyph: ""
    property bool secondary: false
    readonly property color ink: !enabled ? Theme.muted : secondary ? Theme.ink : "white"
    implicitWidth: Math.max(76, label.implicitWidth + 28 + (glyph ? 23 : 0))
    implicitHeight: 34
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    HoverHandler { cursorShape: button.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }
    background: Rectangle {
        radius: 6
        color: !button.enabled ? Theme.hover
             : button.secondary ? (button.down ? Theme.pressed : button.hovered ? Theme.hover : Theme.panel)
             : button.down ? "#1e5894" : button.hovered ? "#2c7bc2" : Theme.button
        border.width: button.visualFocus ? 2 : button.secondary && button.enabled ? 1 : 0
        border.color: button.visualFocus ? Theme.accent : Theme.edge
        Behavior on color { ColorAnimation { duration: 90 } }
    }
    contentItem: Item {
        Row {
            anchors.centerIn: parent
            spacing: 7
            Glyph { visible: button.glyph !== ""; name: button.glyph; size: 16; color: button.ink; anchors.verticalCenter: parent.verticalCenter }
            UiText { id: label; text: button.text; color: button.ink; font.weight: Font.Medium }
        }
    }
}
