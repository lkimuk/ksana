import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: row
    required property string path
    height: 34
    spacing: 8
    Glyph { name: "store"; size: 14; color: Theme.muted; Layout.leftMargin: 34 }
    UiText {
        text: row.path.split(/[\\/]/).pop()
        Layout.fillWidth: true
        elide: Text.ElideMiddle
        font.family: Theme.mono
        color: Theme.secondary
        HoverHandler { id: hover }
        ToolTip.delay: 700
        ToolTip.visible: hover.hovered
        ToolTip.text: row.path
    }
    IconButton {
        glyph: timer.running ? "check" : "copy"
        hint: timer.running ? "已复制" : "复制路径"
        size: 14
        onClicked: { applicationController.copyToClipboard(row.path); timer.restart() }
        Timer { id: timer; interval: 1400 }
    }
}
