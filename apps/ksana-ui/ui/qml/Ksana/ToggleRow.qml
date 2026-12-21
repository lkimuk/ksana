import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Switch {
    id: toggle
    Layout.fillWidth: true
    implicitHeight: 32
    padding: 0
    rightPadding: 46
    hoverEnabled: true
    indicator: Rectangle {
        x: toggle.width - width - 1
        y: (toggle.height - height) / 2
        implicitWidth: 34
        implicitHeight: 19
        radius: 10
        color: toggle.checked ? Theme.button : Theme.pressed
        border.color: toggle.visualFocus || toggle.hovered ? Theme.accent : toggle.checked ? Theme.button : Theme.edge
        Rectangle {
            width: 13; height: 13; radius: 7
            x: toggle.checked ? 18 : 3
            y: 3
            color: toggle.checked ? "white" : Theme.secondary
            Behavior on x { NumberAnimation { duration: 100 } }
        }
    }
    contentItem: UiText { text: toggle.text; font.pixelSize: 13; color: toggle.enabled ? Theme.ink : Theme.muted }
}
