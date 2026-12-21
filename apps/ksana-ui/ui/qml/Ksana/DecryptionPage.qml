import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var decryptionController
    required property var databaseController
    readonly property var stateData: decryptionController
    readonly property bool failed: !stateData.busy && stateData.targetCount > 0 && !stateData.decryptedCount
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 15
        PageHeader {
            title: "数据库解密"
            detail: root.databaseController.selectedAccount || "尚未选择账号"
            PrimaryButton {
                text: root.stateData.busy ? "处理中…" : "开始解密"
                glyph: "key"
                enabled: root.databaseController.hasDatabases && !root.stateData.busy
                onClicked: root.stateData.decryptDatabases(root.databaseController.databasePaths())
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14
            Panel {
                title: "处理选项"
                Layout.preferredWidth: Math.min(390, root.width * 0.45)
                Layout.fillHeight: true
                ScrollView {
                    id: scroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: availableWidth
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ColumnLayout {
                        width: scroll.availableWidth - 10
                        enabled: !root.stateData.busy
                        spacing: 12
                        WorkflowField {
                            label: "数据库输出根目录"
                            value: root.stateData.outputDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.stateData.outputDir = value }
                        }
                        WorkflowField {
                            label: "快照根目录"
                            value: root.stateData.snapshotDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.stateData.snapshotDir = value }
                        }
                        WorkflowField {
                            label: "缓存文件（账号共享）"
                            value: root.stateData.keyCachePath
                            pickerMode: "file"
                            nameFilters: ["缓存文件 (*.txt *.cache)", "所有文件 (*)"]
                            onValueEdited: function(value) { root.stateData.keyCachePath = value }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.topMargin: 6; implicitHeight: 1; color: Theme.line }
                        ToggleRow { text: "先创建快照"; checked: root.stateData.snapshotFirst; onToggled: root.stateData.snapshotFirst = checked }
                        ToggleRow { text: "使用密钥缓存"; checked: root.stateData.useKeyCache; onToggled: root.stateData.useKeyCache = checked }
                        ToggleRow { text: "保存已验证的缓存"; checked: root.stateData.saveKeyCache; onToggled: root.stateData.saveKeyCache = checked }
                        ToggleRow { text: "禁用进程扫描"; checked: root.stateData.noScan; onToggled: root.stateData.noScan = checked }
                    }
                }
            }
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: "处理结果"
                detail: root.stateData.busy ? "正在处理…" : ""
                RowLayout {
                    Layout.fillWidth: true
                    StatTile { label: "已发现"; value: root.databaseController.databaseCount; Layout.fillWidth: true }
                    StatTile { label: "目标"; value: root.stateData.targetCount; Layout.fillWidth: true }
                    StatTile { label: "可用"; value: root.stateData.decryptedCount; Layout.fillWidth: true }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
                WorkflowNotice {
                    Layout.fillWidth: true
                    visible: root.failed
                    tone: "warning"
                    title: "未生成可用的数据库"
                    detail: root.stateData.status
                }
                ArtifactListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: root.stateData.artifactModel
                    emptyText: root.stateData.busy ? "正在处理…" : "暂无输出文件"
                }
                UiText {
                    text: root.stateData.accountOutputDir
                    Layout.fillWidth: true
                    font.pixelSize: 12
                    elide: Text.ElideMiddle
                    color: Theme.muted
                    ToolTip.text: text
                    ToolTip.visible: hover.hovered
                    HoverHandler { id: hover }
                }
            }
        }
    }
}
