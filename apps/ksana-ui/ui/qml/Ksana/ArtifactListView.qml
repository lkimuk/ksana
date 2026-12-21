import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: root
    property string emptyText: "暂无文件"
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    delegate: Rectangle {
        id: row
        width: ListView.view.width
        height: 56
        radius: 5
        color: hover.hovered ? Theme.hover : "transparent"
        HoverHandler { id: hover }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 7
            anchors.rightMargin: 8
            spacing: 10
            Glyph { name: model.kind === "sqlite" ? "store" : model.kind === "failed" ? "info" : "box"; color: model.kind === "failed" ? Theme.warning : Theme.accent }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                UiText { text: model.path.split(/[\\/]/).pop() || model.kind; elide: Text.ElideMiddle; Layout.fillWidth: true }
                UiText {
                    text: ({sqlite: "可用数据库", failed: "未完成", snapshot: "快照", "key-cache": "缓存", "process-scan": "扫描"})[model.kind] || model.kind
                    color: Theme.muted; font.pixelSize: 11; Layout.fillWidth: true
                }
            }
            IconButton { glyph: "copy"; hint: "复制路径"; enabled: !!model.path; onClicked: applicationController.copyToClipboard(model.path) }
        }
        ToolTip.visible: hover.hovered
        ToolTip.delay: 650
        ToolTip.text: model.path + (model.detail ? "\n" + model.detail : "")
    }
    EmptyStatePanel { visible: !root.count; title: root.emptyText }
}
