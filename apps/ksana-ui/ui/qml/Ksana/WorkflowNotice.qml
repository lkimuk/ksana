import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: notice
    required property var controller
    required property var database
    required property string version
    signal copyRequested(string summary)

    // Keep a snapshot of the last explicit run. File discovery has its own counts.
    property string phase: "idle"
    property string account: ""
    property string sourceRoot: ""
    property string outcomeCode: ""
    property int targets: 0
    property int completed: 0
    property double startedAt: 0
    property double finishedAt: 0
    property double elapsed: 0
    readonly property bool running: phase === "running"
    readonly property bool hasRun: phase !== "idle"
    readonly property string duration: elapsed < 1000 && !running ? Math.round(elapsed) + " 毫秒"
                                       : (elapsed / 1000).toFixed(1) + " 秒"
    readonly property string title: ({running: "正在解密", success: "解密成功", partial: "部分成功",
                                      failed: "解密失败", interrupted: "任务异常结束", idle: "尚未执行"})[phase]
    readonly property string resultText: running ? "共 " + targets + " 个数据库"
                                         : phase === "interrupted" ? "未能取得处理结果"
                                         : "成功 " + completed + " / " + targets + " 个数据库"
    readonly property string reason: phase === "failed" && outcomeCode === "unverified" ? "未找到通过验证的密钥。"
                                    : phase === "failed" && outcomeCode === "cacheMiss" ? "缓存未匹配，已禁用进程扫描。"
                                    : phase === "failed" ? "本次未生成可用数据库。"
                                    : phase === "partial" ? (targets - completed) + " 个数据库未完成。"
                                    : phase === "interrupted" ? "未收到完整的任务结果。" : ""
    readonly property string stamp: hasRun ? Qt.formatDateTime(new Date(running ? startedAt : finishedAt), "yyyy-MM-dd HH:mm:ss") : ""
    readonly property string summary: title + "  ·  " + resultText + "  ·  " + (running ? "已用时 " : "耗时 ") + duration
    // Only allow display strings built from counts and times into the clipboard.
    readonly property string diagnostic: !hasRun ? "" : "Ksana v" + version + "\n" + summary + "\n开始："
        + Qt.formatDateTime(new Date(startedAt), "yyyy-MM-dd HH:mm:ss")
        + (running ? "" : "\n结束：" + stamp) + (reason ? "\n" + reason : "")
    readonly property color tone: running ? Theme.accent : phase === "success" ? Theme.success
                                 : phase === "partial" ? Theme.warning : Theme.failure

    Connections {
        target: notice.controller
        function onTaskStarted(targets) {
            copied.stop()
            notice.account = notice.database.selectedAccount
            notice.sourceRoot = notice.database.rootPath
            notice.outcomeCode = ""
            notice.targets = targets
            notice.completed = 0
            notice.startedAt = Date.now()
            notice.finishedAt = 0
            notice.elapsed = 0
            notice.phase = "running"
        }
        function onTaskFinished(completed, outcome) {
            if (!notice.running)
                return
            copied.stop()
            notice.finishedAt = Date.now()
            notice.elapsed = Math.max(0, notice.finishedAt - notice.startedAt)
            notice.outcomeCode = outcome
            notice.completed = completed
            notice.phase = outcome === "interrupted" ? "interrupted" : completed <= 0 ? "failed"
                         : completed < notice.targets ? "partial" : "success"
        }
    }
    Connections {
        target: notice.database
        function onAccountReady() {
            if (notice.database.selectedAccount !== notice.account || notice.database.rootPath !== notice.sourceRoot) {
                notice.phase = "idle"
                notice.outcomeCode = ""
                notice.account = ""
                notice.sourceRoot = ""
                notice.targets = 0
                notice.completed = 0
                notice.startedAt = 0
                notice.finishedAt = 0
                notice.elapsed = 0
                copied.stop()
            }
        }
    }
    Timer {
        interval: 200
        repeat: true
        running: notice.running
        onTriggered: notice.elapsed = Math.max(0, Date.now() - notice.startedAt)
    }
    Timer { id: copied; interval: 1600 }

    implicitHeight: 65
    radius: Theme.radius
    color: Theme.panel
    border.color: Theme.line
    Accessible.role: Accessible.StaticText
    Accessible.name: summary + " " + reason
    Rectangle { x: 1; y: 9; width: 3; height: parent.height - 18; radius: 1; color: notice.tone }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 12
        spacing: 10
        Glyph {
            visible: !notice.running
            name: notice.phase === "success" ? "check" : "info"
            color: notice.tone
            size: 18
        }
        Glyph {
            visible: notice.running
            name: "sync"
            color: notice.tone
            size: 18
            RotationAnimator on rotation { from: 0; to: 360; duration: 1200; loops: Animation.Infinite; running: notice.running && notice.visible }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5
            RowLayout {
                Layout.fillWidth: true
                spacing: 13
                UiText { text: notice.title; font.weight: Font.DemiBold; color: notice.tone }
                UiText { text: notice.resultText; font.pixelSize: 12 }
                UiText { text: notice.reason; color: Theme.secondary; Layout.fillWidth: true; font.pixelSize: 12 }
            }
            UiText {
                Layout.fillWidth: true
                text: (notice.running ? "开始于 " : "完成于 ") + notice.stamp + "    ·    "
                      + (notice.running ? "已用时 " : "耗时 ") + notice.duration + "    ·    账号 " + notice.account
                elide: Text.ElideMiddle
                font.pixelSize: 12
                color: Theme.secondary
            }
        }
        PrimaryButton {
            objectName: "copyTaskSummary"
            text: copied.running ? "已复制" : "复制摘要"
            glyph: copied.running ? "check" : "copy"
            secondary: true
            ToolTip.text: "仅复制版本、时间、数量和结果，不含账号、路径或密钥"
            ToolTip.visible: hovered
            ToolTip.delay: 450
            onClicked: { notice.copyRequested(notice.diagnostic); copied.restart() }
        }
    }
}
