import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: notice
    required property WorkflowStatus task
    property bool offerDetails: true
    signal copyRequested(string summary)
    signal failuresRequested()
    readonly property color tone: task.running ? Theme.accent : task.phase === "success" ? Theme.success
                                 : task.phase === "partial" || task.phase === "cancelled" ? Theme.warning : Theme.failure
    Connections {
        target: notice.task
        function onPhaseChanged() { copied.stop() }
    }
    Timer { id: copied; interval: 1600 }
    implicitHeight: 65
    radius: Theme.radius
    color: Theme.panel
    border.color: Theme.line
    Accessible.role: Accessible.StaticText
    Accessible.name: task.summary + " " + task.reason
    Rectangle { x: 1; y: 9; width: 3; height: parent.height - 18; radius: 1; color: notice.tone }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 12
        spacing: 10
        Glyph {
            visible: !notice.task.running
            name: notice.task.phase === "success" ? "check" : "info"
            color: notice.tone
            size: 18
        }
        Glyph {
            visible: notice.task.running
            name: "sync"
            color: notice.tone
            size: 18
            RotationAnimator on rotation { from: 0; to: 360; duration: 1200; loops: Animation.Infinite; running: notice.task.running && notice.visible }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 5
            RowLayout {
                Layout.fillWidth: true
                spacing: 13
                UiText { text: notice.task.title; font.weight: Font.DemiBold; color: notice.tone }
                UiText { text: notice.task.resultText; font.pixelSize: 12 }
                UiText { text: notice.task.reason; color: Theme.secondary; Layout.fillWidth: true; font.pixelSize: 12 }
            }
            UiText {
                Layout.fillWidth: true
                text: (notice.task.running ? "开始于 " : "结束于 ") + notice.task.stamp + "    ·    "
                      + (notice.task.running ? "已用时 " : "耗时 ") + notice.task.duration + "    ·    账号 " + notice.task.account
                elide: Text.ElideMiddle
                font.pixelSize: 12
                color: Theme.secondary
            }
        }
        PrimaryButton {
            objectName: "viewTaskFailures"
            visible: notice.offerDetails && notice.task.canInspectFailures
            text: "查看失败项"
            secondary: true
            onClicked: notice.failuresRequested()
        }
        PrimaryButton {
            objectName: "copyTaskSummary"
            text: copied.running ? "已复制" : "复制摘要"
            glyph: copied.running ? "check" : "copy"
            secondary: true
            ToolTip.text: "仅复制版本、时间、数量和结果，不含账号、路径或密钥"
            ToolTip.visible: hovered
            ToolTip.delay: 450
            onClicked: { notice.copyRequested(notice.task.diagnostic); copied.restart() }
        }
    }
}
