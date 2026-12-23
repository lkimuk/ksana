import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var databaseController
    required property var decryptionController
    required property bool accountBusy
    readonly property var db: databaseController
    readonly property var dataState: decryptionController
    readonly property int total: db.databaseCount
    readonly property int available: dataState.decryptedCount
    readonly property string source: (db.rootPath || db.defaultRootPath).replace(/\\/g, "/").replace(/\/$/, "")
    signal discoverDefaultRequested()
    signal chooseRootRequested()
    signal openViewRequested(string view)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        anchors.topMargin: root.height < 540 ? 10 : Theme.margin
        anchors.bottomMargin: root.height < 540 ? 10 : Theme.margin
        spacing: root.height < 540 ? 9 : 15
        PageHeader {
            title: "数据概览"
            detail: root.db.busy ? "正在扫描本地目录…" : root.total ? "当前账号的本地微信数据" : "选择包含微信账号文件夹的根目录"
            PrimaryButton { text: "选择目录"; glyph: "files"; secondary: true; enabled: !root.accountBusy; onClicked: root.chooseRootRequested() }
            PrimaryButton { text: root.db.busy ? "扫描中…" : "重新扫描"; glyph: "sync"; enabled: !root.accountBusy; onClicked: root.discoverDefaultRequested() }
        }
        Panel {
            Layout.fillWidth: true
            title: "账号摘要"
            detail: root.db.accountCount ? "已发现 " + root.db.accountCount + " 个账号" : ""
            RowLayout {
                Layout.fillWidth: true
                spacing: 22
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 500
                    spacing: 8
                    InfoRow { label: "当前账号"; value: root.db.selectedAccount || "未选择" }
                    InfoRow { label: "数据目录"; value: root.source; copyable: true }
                    InfoRow { label: "输出目录"; value: root.dataState.accountOutputDir; copyable: true }
                }
                Rectangle { implicitWidth: 1; Layout.fillHeight: true; color: Theme.line }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 290
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !root.dataState.busy
                        UiText { text: "可用数据库"; Layout.fillWidth: true; color: Theme.secondary }
                        UiText { text: root.available + " / " + root.total; font.weight: Font.DemiBold; font.pixelSize: 15 }
                    }
                    ProgressBar {
                        Layout.fillWidth: true
                        visible: root.dataState.busy
                        indeterminate: visible
                    }
                    Rectangle {
                        visible: !root.dataState.busy
                        Layout.fillWidth: true
                        implicitHeight: 7
                        radius: 3
                        color: Theme.edge
                        Rectangle {
                            height: parent.height; radius: parent.radius
                            width: root.total ? Math.min(1, root.available / root.total) * parent.width : 0
                            color: Theme.mark
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Glyph {
                            visible: !root.dataState.busy
                            readonly property bool complete: root.total > 0 && root.available === root.total
                            name: complete ? "check" : "info"
                            size: 15
                            color: complete ? Theme.success : root.available ? Theme.warning : Theme.muted
                        }
                        UiText {
                            Layout.fillWidth: true
                            font.pixelSize: 12; color: Theme.secondary
                            text: root.dataState.busy ? "正在处理数据库…" : !root.total ? "等待扫描" : !root.available ? "当前账号还没有可用数据" : root.available === root.total ? "全部可用" : "还有 " + (root.total - root.available) + " 个数据库不可用"
                        }
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14
            DatabasePage {
                Layout.fillWidth: true
                Layout.preferredWidth: 520
                Layout.fillHeight: true
                databaseController: root.db
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 350
                Layout.minimumWidth: 285
                Layout.fillHeight: true
                spacing: 14
                Panel {
                    Layout.fillWidth: true
                    title: "处理状态"
                    InfoRow { label: "数据来源"; value: root.dataState.scannedKeyCount ? "本次扫描" : root.dataState.cachedKeyCount ? "已验证缓存" : root.available ? "已有 SQLite 文件" : "暂无可用文件" }
                    InfoRow { label: "共享缓存"; value: root.dataState.keyCacheEntryCount + " 条（所有账号）" }
                    InfoRow { label: "已验证"; value: "缓存 " + root.dataState.cachedKeyCount + "   ·   扫描 " + root.dataState.scannedKeyCount }
                    InfoRow { visible: root.dataState.cacheMissCount > 0; label: "未命中"; value: root.dataState.cacheMissCount + " 个数据库" }
                    PrimaryButton {
                        Layout.topMargin: 3
                        Layout.fillWidth: true
                        text: root.dataState.busy ? "正在处理…" : "数据库解密"
                        glyph: "key"
                        enabled: root.total > 0 && !root.accountBusy
                        onClicked: root.dataState.decryptDatabases(root.db.databasePaths())
                    }
                }
                Panel {
                    visible: root.height >= (root.dataState.cacheMissCount > 0 ? 685 : 650)
                    Layout.fillWidth: true
                    title: "内容浏览"
                    BrowseRow { glyph: "chat"; label: "消息"; onClicked: root.openViewRequested("messages") }
                    BrowseRow { glyph: "feed"; label: "朋友圈"; onClicked: root.openViewRequested("moments") }
                }
                UiText {
                    visible: root.total > 0 && !root.available && !root.dataState.busy && root.height > 685
                    text: "旧版共用目录中的文件未标明账号，不会自动归入当前账号。"
                    color: Theme.muted; font.pixelSize: 12; wrapMode: Text.Wrap; maximumLineCount: 3
                    Layout.fillWidth: true; Layout.leftMargin: 3; Layout.rightMargin: 3
                }
                Item { Layout.fillHeight: true }
            }
        }
    }

    component InfoRow: RowLayout {
        id: field
        required property string label
        required property string value
        property bool copyable: false
        Layout.fillWidth: true
        Layout.preferredHeight: 23
        spacing: 8
        UiText { text: field.label; color: Theme.muted; font.pixelSize: 12; Layout.preferredWidth: 64 }
        UiText {
            text: field.value; Layout.fillWidth: true; elide: Text.ElideMiddle
            ToolTip.visible: truncated && hover.hovered
            ToolTip.text: text
            HoverHandler { id: hover }
        }
        IconButton {
            visible: field.copyable
            glyph: copied.running ? "check" : "copy"; hint: copied.running ? "已复制" : "复制路径"; size: 14
            implicitHeight: 23; implicitWidth: 24
            onClicked: { applicationController.copyToClipboard(field.value); copied.restart() }
            Timer { id: copied; interval: 1300 }
        }
    }
    component BrowseRow: AbstractButton {
        id: action
        required property string label
        required property string glyph
        Layout.fillWidth: true
        implicitHeight: 35
        leftPadding: 6; rightPadding: 5
        hoverEnabled: true
        Accessible.name: label
        background: Rectangle { radius: 5; color: action.down ? Theme.pressed : action.hovered || action.visualFocus ? Theme.hover : "transparent" }
        contentItem: RowLayout {
            spacing: 10
            Glyph { name: action.glyph; color: Theme.secondary }
            UiText { text: action.label; Layout.fillWidth: true }
            Glyph { name: "next"; size: 14; color: Theme.muted }
        }
    }
}
