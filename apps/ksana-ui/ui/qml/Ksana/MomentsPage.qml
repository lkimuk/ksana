import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var momentController
    property var databaseController
    property var decryptionController
    property bool active: false
    property bool autoUseArtifactsAfterDecrypt: false

    readonly property bool hasDecryptedArtifacts: decryptionController !== null
                                               && decryptionController !== undefined
                                               && decryptionController.hasDecryptedSqlites
    readonly property bool hasDatabaseController: databaseController !== null && databaseController !== undefined
    readonly property bool hasDiscoveredDatabases: hasDatabaseController && databaseController.databaseCount > 0
    readonly property bool decryptionBusy: decryptionController !== null
                                           && decryptionController !== undefined
                                           && decryptionController.busy
    readonly property bool hasSnsPath: momentController !== null
                                  && momentController !== undefined
                                  && momentController.snsDbPath.length > 0
    readonly property int postCount: momentController ? momentController.postCount : 0

    signal openViewRequested(string view)

    onActiveChanged: {
        if (active) {
            root.ensureMomentsReady()
        }
    }

    Component.onCompleted: {
        if (root.active) {
            root.ensureMomentsReady()
        }
    }

    function ensureMomentsReady() {
        if (!root.active || !root.momentController || root.momentController.busy) {
            return
        }
        if (root.hasSnsPath) {
            if (root.momentController.status === "Ready") {
                root.momentController.loadMoments()
            }
            return
        }
        if (root.hasDecryptedArtifacts) {
            root.useDecryptedArtifacts(true)
        }
    }

    Connections {
        target: root.databaseController
        function onAccountReady() {
            feed.positionViewAtBeginning()
            root.autoUseArtifactsAfterDecrypt = false
            if (root.active && root.decryptionController.hasDecryptedSqlites)
                root.useDecryptedArtifacts(true)
        }
    }

    function useDecryptedArtifacts(autoLoad) {
        if (!root.momentController || !root.decryptionController) {
            return false
        }
        const snsPath = root.decryptionController.artifactPathForRole("moments")
        root.momentController.snsDbPath = snsPath
        if (snsPath.length <= 0) {
            return false
        }
        if (autoLoad && !root.momentController.busy) {
            root.momentController.loadMoments()
        }
        return true
    }

    function decryptDiscoveredFromMoments() {
        if (!root.hasDiscoveredDatabases || !root.decryptionController || root.decryptionController.busy) {
            root.openViewRequested("decrypt")
            return
        }
        root.autoUseArtifactsAfterDecrypt = true
        root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
    }

    function refreshMoments() {
        if (root.momentController.busy || root.decryptionBusy)
            return
        root.momentController.clear()
        root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths())
        root.useDecryptedArtifacts(true)
    }

    Connections {
        target: root.decryptionController
        function onSummaryChanged() {
            if (!root.autoUseArtifactsAfterDecrypt || !root.decryptionController || root.decryptionController.busy) {
                return
            }
            root.autoUseArtifactsAfterDecrypt = false
            root.useDecryptedArtifacts(true)
        }
    }

    readonly property bool working: decryptionBusy || momentController.busy
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 15
        PageHeader {
            title: "朋友圈"
            detail: root.working ? "正在处理…" : root.postCount ? "已加载 " + root.postCount + " 条动态" : root.databaseController.selectedAccount || "未选择账号"
            PrimaryButton { text: "刷新"; glyph: "sync"; secondary: true; enabled: root.hasDiscoveredDatabases && !root.working; onClicked: root.refreshMoments() }
            PrimaryButton { text: "下载媒体"; glyph: "save"; enabled: root.postCount > 0 && !root.working; onClicked: root.momentController.downloadMedia() }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                inset: 8
                ListView {
                    id: feed
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    model: root.momentController.momentModel
                    delegate: Item {
                        id: post
                        width: feed.width
                        height: postLayout.implicitHeight + 36
                        readonly property string author: model.nickname || model.username || "未知用户"
                        Rectangle { anchors.bottom: parent.bottom; x: 13; width: parent.width - 26; height: 1; color: Theme.line }
                        RowLayout {
                            id: postLayout
                            anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 14; rightMargin: 18; topMargin: 18 }
                            spacing: 13
                            Avatar { label: post.author.slice(0, 1); size: 38; Layout.alignment: Qt.AlignTop }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 9
                                RowLayout {
                                    Layout.fillWidth: true
                                    UiText { text: post.author; color: Theme.accent; font.weight: Font.DemiBold; font.pixelSize: 14; Layout.fillWidth: true }
                                    UiText { text: model.createTime; font.pixelSize: 11; color: Theme.muted }
                                }
                                UiText {
                                    text: model.content || (model.mediaCount ? "[媒体动态]" : "[无文字内容]")
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    elide: Text.ElideNone
                                    font.pixelSize: 14
                                    lineHeight: 1.28
                                }
                                RowLayout {
                                    visible: !!model.location
                                    Layout.fillWidth: true
                                    Glyph { name: "pin"; size: 13; color: Theme.muted }
                                    UiText { text: model.location; Layout.fillWidth: true; font.pixelSize: 12; color: Theme.secondary }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 3
                                    spacing: 18
                                    CountLabel { glyph: "picture"; value: model.mediaCount; label: "媒体" }
                                    CountLabel { glyph: "heart"; value: model.likeCount; label: "赞" }
                                    CountLabel { glyph: "chat"; value: model.commentCount; label: "评论" }
                                }
                            }
                        }
                    }
                    EmptyStatePanel {
                        visible: !root.postCount
                        glyph: "feed"
                        title: root.working ? "正在加载朋友圈…" : root.hasSnsPath ? "未读取到动态" : "当前账号暂无朋友圈数据"
                        detail: root.working ? "" : !root.hasDiscoveredDatabases ? "请在数据概览中选择微信数据目录。" : !root.hasSnsPath ? "当前账号的输出目录中没有可用的朋友圈数据库。" : root.momentController.status
                        actionText: root.working ? "" : root.hasSnsPath ? "重新加载" : !root.hasDiscoveredDatabases ? "返回概览" : "解密数据库"
                        actionIcon: root.hasSnsPath ? "sync" : !root.hasDiscoveredDatabases ? "overview" : "key"
                        onActionRequested: root.hasSnsPath ? root.refreshMoments() : root.hasDiscoveredDatabases ? root.decryptDiscoveredFromMoments() : root.openViewRequested("overview")
                    }
                }
            }
            Panel {
                Layout.preferredWidth: Math.min(310, root.width * 0.33)
                Layout.fillHeight: true
                title: "媒体文件"
                detail: results.count ? results.count + " 项" : ""
                ArtifactListView {
                    id: results
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: root.momentController.mediaModel
                    emptyText: root.working && root.postCount ? "正在下载…" : "暂无下载记录"
                }
            }
        }
    }
    component CountLabel: RowLayout {
        id: metric
        required property string glyph
        required property int value
        required property string label
        spacing: 5
        Glyph { name: metric.glyph; size: 15; color: Theme.muted }
        UiText { text: metric.label + " " + metric.value; color: Theme.secondary; font.pixelSize: 12 }
    }
}
