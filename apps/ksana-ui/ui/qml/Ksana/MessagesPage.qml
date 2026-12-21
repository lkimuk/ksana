import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var messageController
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
    readonly property bool hasMessagePath: messageController !== null
                                        && messageController !== undefined
                                        && messageController.messageDbPath.length > 0
    readonly property int conversationCount: messageController ? messageController.conversationCount : 0
    readonly property int messageCount: messageController ? messageController.exportedCount : 0
    readonly property bool hasSelectedConversation: messageController
                                                    && messageController.selectedConversationId.length > 0

    signal openViewRequested(string view)

    onActiveChanged: {
        if (active) {
            root.ensureMessagesReady()
        }
    }

    Component.onCompleted: {
        if (root.active) {
            root.ensureMessagesReady()
        }
    }

    function ensureMessagesReady() {
        if (!root.active || !root.messageController || root.messageController.busy) {
            return
        }
        if (root.hasMessagePath) {
            if (root.messageController.status === "Ready") {
                root.applySelfUsername()
                root.messageController.loadMessages()
            }
            return
        }
        if (root.hasDecryptedArtifacts)
            root.useDecryptedArtifacts(true)
    }

    Connections {
        target: root.databaseController
        function onAccountReady() {
            search.clear()
            conversations.positionViewAtBeginning()
            root.autoUseArtifactsAfterDecrypt = false
            if (root.active && root.decryptionController.hasDecryptedSqlites)
                root.useDecryptedArtifacts(true)
        }
    }

    function useDecryptedArtifacts(autoLoad) {
        if (!root.messageController || !root.decryptionController) {
            return
        }
        root.applySelfUsername()
        const messagePath = root.decryptionController.artifactPathForRole("message")
        const contactsPath = root.decryptionController.artifactPathForRole("contacts")
        const headImagesPath = root.decryptionController.artifactPathForRole("head-images")
        root.messageController.messageDbPath = messagePath
        root.messageController.contactsDbPath = contactsPath
        root.messageController.headImagesDbPath = headImagesPath
        if (autoLoad && messagePath.length > 0 && !root.messageController.busy) {
            root.messageController.loadMessages()
        }
    }

    function applySelfUsername() {
        if (!root.messageController || !root.databaseController) {
            return
        }
        const self = root.databaseController.selfUsernameForRole("message")
        if (self.length > 0 && root.messageController.selfUsername !== self) {
            root.messageController.selfUsername = self
        }
    }

    function decryptDiscoveredFromMessages() {
        if (!root.hasDiscoveredDatabases || !root.decryptionController || root.decryptionController.busy) {
            root.openViewRequested("decrypt")
            return
        }
        root.autoUseArtifactsAfterDecrypt = true
        root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
    }

    function refreshMessages() {
        if (root.messageController.busy || root.decryptionBusy)
            return
        root.messageController.clear()
        root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths())
        root.useDecryptedArtifacts(true)
    }

    function shortTime(value) {
        if (!value || value.length === 0) {
            return ""
        }
        return value.length >= 16 ? value.slice(5, 16) : value
    }

    Connections {
        target: root.decryptionController
        function onSummaryChanged() {
            if (!root.autoUseArtifactsAfterDecrypt || !root.decryptionController || root.decryptionController.busy) {
                return
            }
            root.autoUseArtifactsAfterDecrypt = false
            if (root.decryptionController.hasDecryptedSqlites) {
                root.useDecryptedArtifacts(true)
            }
        }
    }

    readonly property bool working: decryptionBusy || messageController.busy
    readonly property string query: search.text.trim().toLowerCase()
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            Layout.preferredWidth: Math.min(316, root.width * 0.36)
            Layout.fillHeight: true
            color: Theme.panel
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: 14
                    spacing: 8
                    UiText { text: "消息"; font.pixelSize: 18; font.weight: Font.DemiBold }
                    UiText { text: root.conversationCount ? root.conversationCount + " 个会话" : ""; font.pixelSize: 12; color: Theme.muted; Layout.fillWidth: true }
                    IconButton { glyph: "sync"; hint: "刷新消息"; enabled: !root.working && root.hasDiscoveredDatabases; onClicked: root.refreshMessages() }
                }
                SearchBox {
                    id: search
                    Layout.fillWidth: true
                    Layout.leftMargin: 14
                    Layout.rightMargin: 14
                    Layout.bottomMargin: 13
                    placeholderText: "搜索会话名称或最近消息"
                    enabled: root.conversationCount > 0
                    objectName: "conversationSearch"
                    onTextChanged: {
                        root.messageController.filterConversations(text)
                        conversations.positionViewAtBeginning()
                    }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
                ListView {
                    id: conversations
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    model: root.messageController.filteredConversations
                    delegate: AbstractButton {
                        id: conversation
                        readonly property bool selected: root.messageController.selectedConversationId === model.conversationId
                        width: conversations.width
                        height: 69
                        padding: 0
                        leftPadding: 15
                        rightPadding: 15
                        hoverEnabled: true
                        Accessible.name: model.title
                        onClicked: root.messageController.selectConversation(model.conversationId)
                        background: Rectangle {
                            color: conversation.selected ? Theme.selected : conversation.hovered || conversation.visualFocus ? Theme.hover : "transparent"
                        }
                        contentItem: RowLayout {
                            spacing: 11
                            Avatar { label: model.title.slice(0, 1); symbol: model.group ? "people" : ""; size: 38; color: conversation.selected ? Theme.panel : Theme.selected }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 5
                                RowLayout {
                                    Layout.fillWidth: true
                                    UiText { text: model.title; font.weight: Font.DemiBold; Layout.fillWidth: true }
                                    UiText { text: root.shortTime(model.lastTime); font.pixelSize: 11; color: Theme.muted }
                                }
                                UiText { text: model.preview.replace(/[\r\n]+/g, " "); Layout.fillWidth: true; font.pixelSize: 12; color: Theme.secondary }
                            }
                        }
                    }
                    EmptyStatePanel {
                        visible: conversations.count === 0
                        glyph: root.query ? "search" : "chat"
                        title: root.working ? "正在加载…" : root.query ? "没有匹配的会话" : "暂无会话"
                    }
                }
            }
        }
        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.line }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                visible: root.hasSelectedConversation
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 61
                    Layout.leftMargin: 20
                    Layout.rightMargin: 17
                    spacing: 10
                    Glyph { name: root.messageController.selectedConversationGroup ? "people" : "person"; color: Theme.accent; size: 19 }
                    UiText { text: root.messageController.selectedConversationTitle; font.weight: Font.DemiBold; font.pixelSize: 16; Layout.fillWidth: true }
                    UiText { text: root.messageController.selectedConversationMessageCount + " 条消息"; color: Theme.muted; font.pixelSize: 12 }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
                ListView {
                    id: thread
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 15
                    topMargin: 19
                    bottomMargin: 19
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    model: root.messageController.threadMessageModel
                    onCountChanged: Qt.callLater(positionViewAtEnd)
                    Connections {
                        target: root.messageController
                        function onConversationChanged() { Qt.callLater(thread.positionViewAtEnd) }
                    }
                    delegate: Column {
                        id: entry
                        width: thread.width
                        spacing: 6
                        UiText {
                            x: 22
                            width: parent.width - 44
                            horizontalAlignment: model.outgoing ? Text.AlignRight : Text.AlignLeft
                            text: (model.outgoing ? "我   " : model.group ? (model.displayName || model.sender) + "   " : "") + root.shortTime(model.createTime)
                            font.pixelSize: 11
                            color: Theme.muted
                        }
                        Rectangle {
                            width: Math.min(entry.width * 0.8, body.implicitWidth + 26)
                            height: body.height + 18
                            x: model.outgoing ? entry.width - width - 22 : 22
                            radius: 8
                            color: model.outgoing ? Theme.selected : Theme.panel
                            UiText {
                                id: body
                                x: 13; y: 9
                                width: parent.width - 26
                                text: model.content
                                font.pixelSize: 14
                                wrapMode: Text.Wrap
                                lineHeight: 1.2
                                elide: Text.ElideNone
                            }
                        }
                    }
                }
            }
            EmptyStatePanel {
                visible: !root.hasSelectedConversation
                glyph: "chat"
                title: root.working ? "正在加载消息…" : root.conversationCount ? "选择一个会话" : root.hasMessagePath ? "未读取到消息" : "当前账号暂无消息数据"
                detail: root.working || root.conversationCount ? "" : !root.hasDiscoveredDatabases ? "请在数据概览中选择微信数据目录。" : !root.hasMessagePath ? "当前账号的输出目录中没有可用的消息数据库。" : root.messageController.status
                actionText: root.working || root.conversationCount ? "" : root.hasMessagePath ? "重新加载" : !root.hasDiscoveredDatabases ? "返回概览" : "解密数据库"
                actionIcon: root.hasMessagePath ? "sync" : !root.hasDiscoveredDatabases ? "overview" : "key"
                onActionRequested: root.hasMessagePath ? root.refreshMessages() : root.hasDiscoveredDatabases ? root.decryptDiscoveredFromMessages() : root.openViewRequested("overview")
            }
        }
    }
}
