import QtQuick
import QtQuick.Controls

TextField {
    id: box
    implicitHeight: 33
    leftPadding: 32
    rightPadding: 32
    topPadding: 0
    bottomPadding: 0
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.ink
    placeholderTextColor: Theme.muted
    selectByMouse: true
    font.pixelSize: 12
    Accessible.name: placeholderText
    Keys.onEscapePressed: clear()
    background: Rectangle { radius: 5; color: Theme.field; border.color: box.activeFocus ? Theme.mark : Theme.line }
    Glyph { name: "search"; size: 15; anchors.verticalCenter: parent.verticalCenter; x: 10; color: Theme.muted }
    IconButton { glyph: "clear"; size: 14; visible: !!box.text; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; hint: "清空搜索"; onClicked: box.clear() }
}
