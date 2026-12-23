import QtQuick

// The last explicit task is independent of file discovery. A later refresh may
// replace its rows, but never its historical totals or end time.
QtObject {
    id: task
    required property var controller
    required property var database
    required property string version
    required property string stageCode

    property string phase: "idle"
    property string account: ""
    property string sourceRoot: ""
    property string outcomeCode: ""
    property int targets: 0
    property int completed: 0
    property int failed: 0
    property bool resultsCurrent: false
    property double startedAt: 0
    property double finishedAt: 0
    property double elapsed: 0
    readonly property bool running: phase === "running"
    readonly property bool hasRun: phase !== "idle"
    readonly property bool canInspectFailures: resultsCurrent && failed > 0 && (phase === "partial" || phase === "failed")
    readonly property int unresolved: Math.max(0, targets - completed - failed)

    // Never render unknown status strings or backend details in shared summaries.
    function stageLabel(status) {
        switch (status) {
        case "Starting":
        case "Preparing": return "准备任务"
        case "Snapshotting": return "创建快照"
        case "Checking key cache":
        case "Key cache checked":
        case "Key cache skipped":
        case "Scanning Weixin memory":
        case "Process scan complete":
        case "Saving key cache": return "检查处理条件"
        case "Decrypting databases": return "处理数据库"
        default: return "等待进度更新"
        }
    }
    readonly property string stage: running ? stageLabel(stageCode) : ""
    readonly property string duration: elapsed < 1000 && !running ? Math.round(elapsed) + " 毫秒"
                                       : (elapsed / 1000).toFixed(1) + " 秒"
    readonly property string title: ({running: "正在解密", success: "解密成功", partial: "部分成功",
                                      failed: "解密失败", interrupted: "任务异常结束", idle: "尚未执行"})[phase]
    readonly property string resultText: running ? stage + "  ·  共 " + targets + " 个库"
                                         : phase === "interrupted" ? "结果未知"
                                         : "成功 " + completed + " / " + targets + (failed ? "  ·  失败 " + failed : "")
    readonly property string reason: {
        if (phase === "interrupted") return "未收到完整的任务结果。"
        if (phase !== "failed" && phase !== "partial") return ""
        if (outcomeCode === "unverified") return "未找到通过验证的密钥。"
        if (outcomeCode === "cacheMiss") return "缓存未匹配，已禁用进程扫描。"
        return unresolved ? unresolved + " 个库未返回结果。" : ""
    }
    readonly property string stamp: hasRun ? Qt.formatDateTime(new Date(running ? startedAt : finishedAt), "yyyy-MM-dd HH:mm:ss") : ""
    readonly property string summary: title + "  ·  " + resultText + "  ·  " + (running ? "已用时 " : "耗时 ") + duration
    readonly property string diagnostic: !hasRun ? "" : "Ksana v" + version + "\n" + summary + "\n开始："
        + Qt.formatDateTime(new Date(startedAt), "yyyy-MM-dd HH:mm:ss")
        + (running ? "" : "\n结束：" + stamp) + (reason ? "\n" + reason : "")

    function reset() {
        phase = "idle"
        account = sourceRoot = outcomeCode = ""
        targets = completed = failed = 0
        startedAt = finishedAt = elapsed = 0
        resultsCurrent = false
    }
    readonly property Connections taskEvents: Connections {
        target: task.controller
        function onTaskStarted(targets) {
            task.reset()
            task.account = task.database.selectedAccount
            task.sourceRoot = task.database.rootPath
            task.targets = targets
            task.startedAt = Date.now()
            task.phase = "running"
        }
        function onTaskFinished(completed, outcome) {
            if (!task.running) return
            task.finishedAt = Date.now()
            task.elapsed = Math.max(0, task.finishedAt - task.startedAt)
            task.outcomeCode = outcome
            task.completed = completed
            if (outcome === "finished")
                task.failed = Math.min(Math.max(0, task.targets - completed), task.controller.artifactModel.failureCount)
            task.resultsCurrent = true
            task.phase = outcome === "interrupted" ? "interrupted" : completed <= 0 ? "failed"
                       : completed < task.targets ? "partial" : "success"
        }
    }
    readonly property Connections fileEvents: Connections {
        target: task.controller.artifactModel
        function onModelReset() { task.resultsCurrent = false }
    }
    readonly property Connections accountEvents: Connections {
        target: task.database
        function onAccountReady() {
            if (task.database.selectedAccount !== task.account || task.database.rootPath !== task.sourceRoot) task.reset()
        }
    }
    readonly property Timer clock: Timer {
        interval: 200
        repeat: true
        running: task.running
        onTriggered: task.elapsed = Math.max(0, Date.now() - task.startedAt)
    }
}
