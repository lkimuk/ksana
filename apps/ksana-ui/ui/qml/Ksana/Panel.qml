import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    property string title: ""
    property string detail: ""
    property int inset: 16
    default property alias body: interior.data
    color: Theme.panel
    radius: Theme.radius
    border.color: Theme.line
    implicitHeight: interior.implicitHeight + inset * 2 + (title ? 34 : 0)
    readonly property RowLayout heading: RowLayout {
        parent: root
        visible: !!root.title
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: root.inset }
        spacing: 12
        UiText { text: root.title; color: Theme.accent; font.pixelSize: 15; font.weight: Font.DemiBold }
        UiText { text: root.detail; color: Theme.muted; font.pixelSize: 12; Layout.fillWidth: true; horizontalAlignment: Text.AlignRight }
    }
    readonly property ColumnLayout contentLayout: ColumnLayout {
        id: interior
        parent: root
        anchors.fill: parent
        anchors.margins: root.inset
        anchors.topMargin: root.inset + (root.title ? 34 : 0)
        spacing: 10
    }
}
