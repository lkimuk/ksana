pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: root
    property string emptyText: "暂无文件"
    property bool databaseResults: false
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    delegate: Rectangle {
        id: row
        required property var model
        readonly property bool failedDatabase: root.databaseResults && row.model.kind === "failed"
        readonly property string failureLabel: row.model.detail === "no candidate validated" ? "失败 · 未通过验证"
            : row.model.detail === "output in use" ? "失败 · 输出正被其他操作占用"
            : row.model.detail === "input unreadable" ? "失败 · 源文件无法读取"
            : row.model.detail === "verification failed" ? "失败 · 密钥验证未通过"
            : row.model.detail === "write failed" ? "失败 · 写入输出失败"
            : row.model.detail === "processing failed" ? "失败 · 文件处理未完成" : "失败 · 未返回具体原因"
        width: root.width
        height: 56
        radius: 5
        color: hover.hovered ? Theme.hover : "transparent"
        HoverHandler { id: hover }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 7
            anchors.rightMargin: 8
            spacing: 10
            Glyph { name: row.model.kind === "sqlite" ? "store" : row.model.kind === "failed" ? "info" : "box"; color: row.model.kind === "failed" ? Theme.warning : Theme.accent }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                UiText { text: row.model.path.split(/[\\/]/).pop() || row.model.kind; elide: Text.ElideMiddle; Layout.fillWidth: true }
                UiText {
                    text: row.failedDatabase ? row.failureLabel
                        : ({sqlite: "可用数据库", failed: "未完成", snapshot: "快照", "key-cache": "缓存", "process-scan": "扫描"})[row.model.kind] || row.model.kind
                    color: row.failedDatabase ? Theme.failure : Theme.muted; font.pixelSize: 11; Layout.fillWidth: true
                }
            }
            IconButton { glyph: "copy"; hint: "复制路径"; enabled: !!row.model.path; onClicked: applicationController.copyToClipboard(row.model.path) }
        }
        ToolTip.visible: hover.hovered
        ToolTip.delay: 650
        ToolTip.text: row.model.path + (row.failedDatabase ? "\n" + row.failureLabel : row.model.detail ? "\n" + row.model.detail : "")
    }
    EmptyStatePanel { visible: !root.count; title: root.emptyText }
}
