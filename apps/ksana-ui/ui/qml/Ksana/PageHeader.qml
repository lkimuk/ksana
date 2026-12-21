import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root
    required property string title
    property string detail: ""
    Layout.fillWidth: true
    Layout.preferredHeight: 45
    spacing: 9
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 3
        UiText { text: root.title; font.pixelSize: 20; font.weight: Font.DemiBold; Layout.fillWidth: true }
        UiText { text: root.detail; visible: !!text; color: Theme.muted; font.pixelSize: 12; Layout.fillWidth: true; elide: Text.ElideMiddle }
    }
}
