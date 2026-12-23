import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var decryptionController
    required property var databaseController
    required property WorkflowStatus task
    readonly property var stateData: decryptionController
    readonly property bool working: task.running || stateData.busy
    property bool failuresOnly: false
    function showFailures() {
        failuresOnly = task.canInspectFailures
        results.positionViewAtBeginning()
    }
    Connections {
        target: root.task
        function onCanInspectFailuresChanged() {
            if (!root.task.canInspectFailures) root.failuresOnly = false
        }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 15
        PageHeader {
            title: "数据库解密"
            detail: root.databaseController.selectedAccount || "尚未选择账号"
            PrimaryButton {
                objectName: "cancelDecryption"
                visible: root.working && !root.stateData.cancelling
                text: "停止任务"
                glyph: "x"
                secondary: true
                enabled: root.working && !root.stateData.cancelling
                onClicked: root.stateData.cancelDecryption()
            }
            PrimaryButton {
                objectName: "startDecryption"
                text: root.working ? "处理中…" : "开始解密"
                glyph: "key"
                enabled: root.databaseController.hasDatabases && !root.working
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
                        enabled: !root.working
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
                title: root.working ? "任务进度" : root.task.resultsCurrent ? "本次结果" : "已有文件"
                detail: root.working ? "共 " + root.task.targets + " 个数据库" : ""
                ColumnLayout {
                    visible: root.working
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12
                    Item { Layout.fillHeight: true }
                    UiText {
                        objectName: "currentTaskStage"
                        text: root.task.stage
                        Layout.alignment: Qt.AlignHCenter
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }
                    ProgressBar {
                        objectName: "taskActivity"
                        Layout.fillWidth: true
                        Layout.leftMargin: 20
                        Layout.rightMargin: 20
                        from: 0
                        to: 1
                        value: root.task.pageFraction
                        indeterminate: visible && root.working && !root.task.hasPageProgress
                    }
                    UiText {
                        objectName: "taskProgressText"
                        visible: root.task.hasPageProgress
                        text: root.task.pageText
                        Layout.alignment: Qt.AlignHCenter
                        color: Theme.secondary
                        font.pixelSize: 12
                    }
                    UiText {
                        text: root.task.cancelNote || "各库的成功或失败结果会在任务结束后显示。"
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        color: Theme.secondary
                        font.pixelSize: 12
                    }
                    Item { Layout.fillHeight: true }
                }
                RowLayout {
                    visible: !root.working
                    Layout.fillWidth: true
                    StatTile { label: "目标"; value: root.task.resultsCurrent ? root.task.targets : root.stateData.targetCount; Layout.fillWidth: true }
                    StatTile {
                        label: root.task.resultsCurrent ? "成功" : "可用"
                        value: root.task.resultsCurrent ? root.task.completed : root.stateData.decryptedCount
                        Layout.fillWidth: true
                        valueText: root.task.resultsCurrent && root.task.phase === "interrupted" ? "—" : ""
                    }
                    PrimaryButton {
                        visible: root.task.canInspectFailures
                        objectName: "toggleFailedFiles"
                        text: root.failuresOnly ? "显示全部" : "仅看失败 (" + root.task.failed + ")"
                        secondary: true
                        onClicked: {
                            root.failuresOnly = !root.failuresOnly
                            results.positionViewAtBeginning()
                        }
                    }
                }
                Rectangle { visible: !root.working; Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
                ArtifactListView {
                    id: results
                    objectName: "databaseResults"
                    visible: !root.working
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    databaseResults: true
                    model: root.failuresOnly ? root.stateData.artifactModel.failures : root.stateData.artifactModel
                    emptyText: root.task.resultsCurrent && root.task.reason ? root.task.reason : "暂无输出文件"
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
