import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root
    required property string label
    property int value: 0
    property string valueText: ""
    property color accent: Theme.accent
    spacing: 10
    UiText { text: root.label; color: Theme.secondary; font.pixelSize: 12 }
    UiText { text: root.valueText || root.value; font.pixelSize: 15; font.weight: Font.DemiBold; Layout.fillWidth: true }
}
