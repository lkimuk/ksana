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

    function heatmapColor(level) {
        if (level <= 0)
            return Theme.heatmap0
        if (level === 1)
            return Theme.heatmap1
        if (level === 2)
            return Theme.heatmap2
        if (level === 3)
            return Theme.heatmap3
        return Theme.heatmap4
    }

    Menu {
        id: conversationMenu
        property string targetId: ""
        property string targetTitle: ""
        padding: 4
        background: Rectangle {
            implicitWidth: 176
            color: Theme.panel
            border.color: Theme.line
            radius: Theme.radius
        }
        MenuItem {
            id: heatmapMenuItem
            text: "查看聊天热力图"
            implicitHeight: 34
            padding: 0
            hoverEnabled: true
            contentItem: Item {
                UiText {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: heatmapMenuItem.text
                    font.pixelSize: 13
                }
            }
            background: Rectangle {
                color: heatmapMenuItem.highlighted ? Theme.hover : "transparent"
                radius: 4
            }
            onClicked: {
                conversationMenu.close()
                root.messageController.openHeatmap(conversationMenu.targetId, conversationMenu.targetTitle)
                heatmapDialog.open()
            }
        }
    }

    Popup {
        id: heatmapDialog
        objectName: "heatmapDialog"
        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay
        width: Math.min(948, root.width - 24)
        height: heatmapContent.implicitHeight + topPadding + bottomPadding
        padding: 20
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            color: Theme.panel
            border.color: Theme.line
            radius: 10
        }
        Overlay.modal: Rectangle { color: "#99000000" }
        onClosed: {
            heatmapDialog.hoverText = ""
            root.messageController.clearHeatmap()
        }

        property string hoverText: ""
        readonly property int cellGap: 3
        readonly property int cellSize: Math.max(6, Math.min(13,
            Math.floor((width - 40 - 26 - 52 * cellGap) / 53)))
        readonly property int gridWidth: 53 * cellSize + 52 * cellGap
        readonly property int gridHeight: 7 * cellSize + 6 * cellGap
        readonly property var weekdayLabels: [
            { row: 0, text: "一" },
            { row: 2, text: "三" },
            { row: 4, text: "五" }
        ]
        readonly property var legendColors: [
            Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4
        ]

        contentItem: ColumnLayout {
            id: heatmapContent
            spacing: 12
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Glyph { name: "activity"; color: Theme.accent; size: 18 }
                ColumnLayout {
                    spacing: 2
                    UiText {
                        text: root.messageController.heatmapTitle
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    UiText {
                        text: root.messageController.heatmapRangeText
                        font.pixelSize: 11
                        color: Theme.muted
                    }
                }
                Item { Layout.fillWidth: true }
                IconButton {
                    glyph: "x"
                    hint: "关闭"
                    onClicked: heatmapDialog.close()
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                UiText {
                    text: root.messageController.heatmapBusy
                        ? "正在统计…"
                        : "共 " + root.messageController.heatmapTotalCount + " 条消息"
                    font.pixelSize: 12
                    color: Theme.secondary
                }
                UiText {
                    visible: !root.messageController.heatmapBusy
                    text: "活跃 " + root.messageController.heatmapActiveDays + " 天"
                    font.pixelSize: 12
                    color: Theme.secondary
                }
                UiText {
                    visible: !root.messageController.heatmapBusy
                    text: "单日最多 " + root.messageController.heatmapMaxCount + " 条"
                    font.pixelSize: 12
                    color: Theme.secondary
                }
                UiText {
                    visible: !root.messageController.heatmapBusy
                    text: "最长连续 " + root.messageController.heatmapLongestStreak + " 天"
                    font.pixelSize: 12
                    color: Theme.secondary
                }
                Item { Layout.fillWidth: true }
                UiText {
                    text: heatmapDialog.hoverText
                    font.pixelSize: 12
                }
            }
            Item {
                id: heatmapGridArea
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 26 + heatmapDialog.gridWidth
                implicitHeight: monthRow.height + 5 + heatmapDialog.gridHeight

                Item {
                    id: monthRow
                    x: 26
                    width: heatmapDialog.gridWidth
                    height: 15
                    Repeater {
                        model: root.messageController.heatmapMonthLabels
                        delegate: UiText {
                            x: modelData.column * (heatmapDialog.cellSize + heatmapDialog.cellGap)
                            text: modelData.text
                            font.pixelSize: 11
                            color: Theme.muted
                        }
                    }
                }
                Item {
                    y: monthRow.height + 5
                    width: 26
                    height: heatmapDialog.gridHeight
                    Repeater {
                        model: heatmapDialog.weekdayLabels
                        delegate: UiText {
                            y: modelData.row * (heatmapDialog.cellSize + heatmapDialog.cellGap) - 1
                            width: 22
                            horizontalAlignment: Text.AlignRight
                            text: modelData.text
                            font.pixelSize: 10
                            color: Theme.muted
                        }
                    }
                }
                Grid {
                    id: heatmapGrid
                    objectName: "heatmapGrid"
                    x: 26
                    y: monthRow.height + 5
                    flow: Grid.TopToBottom
                    rows: 7
                    columnSpacing: heatmapDialog.cellGap
                    rowSpacing: heatmapDialog.cellGap
                    Repeater {
                        model: root.messageController.heatmapCells
                        delegate: Rectangle {
                            id: heatmapCell
                            width: heatmapDialog.cellSize
                            height: heatmapDialog.cellSize
                            radius: 2
                            color: modelData.future ? "transparent" : root.heatmapColor(modelData.level)
                            border.width: cellHover.containsMouse && !modelData.future ? 1 : 0
                            border.color: Theme.ink
                            MouseArea {
                                id: cellHover
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.NoButton
                                onEntered: {
                                    if (modelData.future)
                                        return
                                    heatmapDialog.hoverText = modelData.date + " · "
                                        + (modelData.count > 0 ? modelData.count + " 条消息" : "无消息")
                                }
                                onExited: heatmapDialog.hoverText = ""
                            }
                        }
                    }
                }
                Item {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    y: monthRow.height + 5
                    height: heatmapDialog.gridHeight
                    visible: root.messageController.heatmapBusy
                    Rectangle {
                        anchors.fill: parent
                        color: Theme.panel
                        opacity: 0.82
                        radius: 4
                    }
                    UiText {
                        anchors.centerIn: parent
                        text: "正在统计聊天频率…"
                        font.pixelSize: 13
                        color: Theme.secondary
                    }
                }
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: false
                Layout.preferredWidth: heatmapGridArea.implicitWidth
                spacing: 4
                UiText {
                    Layout.fillWidth: true
                    text: root.messageController.heatmapError
                    font.pixelSize: 12
                    color: Theme.failure
                }
                UiText { text: "少"; font.pixelSize: 11; color: Theme.muted }
                Repeater {
                    model: heatmapDialog.legendColors
                    delegate: Rectangle {
                        implicitWidth: heatmapDialog.cellSize - 1
                        implicitHeight: implicitWidth
                        radius: 2
                        color: modelData
                    }
                }
                UiText { text: "多"; font.pixelSize: 11; color: Theme.muted }
            }
        }
    }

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
                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: (eventPoint) => {
                                if (model.group)
                                    return
                                conversationMenu.targetId = model.conversationId
                                conversationMenu.targetTitle = model.title
                                const point = conversation.mapToItem(root, eventPoint.position.x, eventPoint.position.y)
                                conversationMenu.popup(root, point.x, point.y)
                            }
                        }
                        background: Rectangle {
                            color: conversation.selected ? Theme.selected : conversation.hovered || conversation.visualFocus ? Theme.hover : "transparent"
                        }
                        contentItem: RowLayout {
                            spacing: 11
                            Avatar {
                                source: model.avatarUrl
                                label: model.title.slice(0, 1)
                                symbol: model.group ? "people" : ""
                                size: 38
                                color: conversation.selected ? Theme.panel : Theme.selected
                            }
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
                    Avatar {
                        objectName: "threadHeaderAvatar"
                        source: root.messageController.selectedConversationAvatarUrl
                        symbol: root.messageController.selectedConversationGroup ? "people" : "person"
                        size: 32
                    }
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
                    delegate: Item {
                        id: entry
                        readonly property string senderName: model.outgoing ? "我"
                            : model.group ? (model.displayName || model.sender)
                            : model.conversationTitle
                        readonly property int inset: 22 + senderAvatar.size + 10
                        width: thread.width
                        height: Math.max(senderAvatar.height, bubble.y + bubble.height)
                        Avatar {
                            id: senderAvatar
                            x: model.outgoing ? entry.width - width - 22 : 22
                            size: 34
                            source: model.senderAvatarUrl
                            label: entry.senderName.slice(0, 1)
                            symbol: label ? "" : "person"
                        }
                        UiText {
                            id: metadata
                            x: model.outgoing ? 22 : entry.inset
                            width: entry.width - entry.inset - 22
                            horizontalAlignment: model.outgoing ? Text.AlignRight : Text.AlignLeft
                            text: ((model.outgoing || model.group) && entry.senderName ? entry.senderName + "   " : "") + root.shortTime(model.createTime)
                            font.pixelSize: 11
                            color: Theme.muted
                        }
                        Rectangle {
                            id: bubble
                            width: Math.min(entry.width - entry.inset - 22, entry.width * 0.8, body.implicitWidth + 26)
                            height: body.height + 18
                            x: model.outgoing ? entry.width - width - entry.inset : entry.inset
                            y: metadata.height + 6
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
