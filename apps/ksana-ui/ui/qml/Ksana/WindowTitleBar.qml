import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: root
    required property Window targetWindow
    required property bool collapsed
    readonly property bool maximized: targetWindow.visibility === Window.Maximized
    signal systemMenuRequested(point globalPosition)
    signal toggleSidebar()
    implicitHeight: 36
    color: Theme.chrome
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
    function toggleMaximize() {
        maximized ? targetWindow.showNormal() : targetWindow.showMaximized()
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onDoubleClicked: function(mouse) { if (mouse.button === Qt.LeftButton) root.toggleMaximize() }
        onPressed: function(mouse) {
            if (mouse.button === Qt.RightButton)
                root.systemMenuRequested(root.mapToGlobal(Qt.point(mouse.x, mouse.y)))
            else
                root.targetWindow.startSystemMove()
        }
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 11
        anchors.bottomMargin: 1
        spacing: 0
        Image { source: "qrc:/icons/ksana.svg"; sourceSize: Qt.size(44, 44); Layout.preferredWidth: 22; Layout.preferredHeight: 22; mipmap: true }
        UiText { text: "Ksana"; font.family: "Segoe UI"; font.pixelSize: 14; font.weight: Font.DemiBold; Layout.leftMargin: 7 }
        Rectangle { Layout.leftMargin: 15; Layout.rightMargin: 7; implicitWidth: 1; implicitHeight: 15; color: Theme.edge }
        IconButton { glyph: "panel"; hint: root.collapsed ? "展开侧栏" : "收起侧栏"; size: 16; onClicked: root.toggleSidebar() }
        Item { Layout.fillWidth: true }
        IconButton { glyph: Theme.dark ? "sun" : "moon"; hint: Theme.dark ? "切换到浅色" : "切换到深色"; onClicked: Theme.toggle() }
        Rectangle { Layout.leftMargin: 8; Layout.rightMargin: 6; implicitWidth: 1; implicitHeight: 15; color: Theme.edge }
        WindowButton { text: "最小化"; mark: "\uE921"; onClicked: root.targetWindow.showMinimized() }
        WindowButton { text: root.maximized ? "还原" : "最大化"; mark: root.maximized ? "\uE923" : "\uE922"; onClicked: root.toggleMaximize() }
        WindowButton { text: "关闭"; mark: "\uE8BB"; closeButton: true; onClicked: root.targetWindow.close() }
    }
    component WindowButton: AbstractButton {
        id: control
        required property string mark
        property bool closeButton: false
        Layout.fillHeight: true
        implicitWidth: 46
        padding: 0
        hoverEnabled: true
        ToolTip.text: text
        ToolTip.visible: hovered
        ToolTip.delay: 500
        background: Rectangle {
            color: control.down ? (control.closeButton ? "#ac1e2a" : Theme.pressed)
                 : control.hovered || control.visualFocus ? (control.closeButton ? "#c42b32" : Theme.hover) : "transparent"
        }
        contentItem: Text {
            text: control.mark
            color: control.closeButton && (control.hovered || control.visualFocus) ? "white" : Theme.ink
            font.family: "Segoe MDL2 Assets"
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            renderType: Text.NativeRendering
        }
    }
}
