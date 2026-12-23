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
                root.messageController.loadMessages(root.decryptionController?.artifactPathForRole("emoticon") ?? "")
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
        root.messageController.useMessageArtifacts(root.decryptionController.decryptedSqlitePaths())
        const contactsPath = root.decryptionController.artifactPathForRole("contacts")
        const headImagesPath = root.decryptionController.artifactPathForRole("head-images")
        root.messageController.contactsDbPath = contactsPath
        root.messageController.headImagesDbPath = headImagesPath
        if (autoLoad && root.hasMessagePath && !root.messageController.busy) {
            root.messageController.loadMessages(root.decryptionController.artifactPathForRole("emoticon"))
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

    component MessageText: TextEdit {
        id: editor
        readOnly: true
        selectByMouse: true
        selectByKeyboard: true
        textFormat: TextEdit.PlainText
        wrapMode: TextEdit.Wrap
        font.family: Theme.family
        font.pixelSize: 14
        color: Theme.ink
        selectionColor: Theme.button
        selectedTextColor: "white"
        persistentSelection: copyMenu.visible && copyMenu.owner === editor
    }

    component CopyArea: MouseArea {
        required property TextEdit editor
        property string fullText: editor.text
        property bool isQuote: false
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: mouse => {
            const selected = editor.selectionStart !== editor.selectionEnd
            copyMenu.owner = editor
            copyMenu.value = selected ? editor.getText(editor.selectionStart, editor.selectionEnd) : fullText
            copyItem.text = selected ? "复制选中内容" : isQuote ? "复制引用原文" : "复制"
            copyMenu.popup(root, mapToItem(root, mouse.x, mouse.y))
        }
    }

    Menu {
        id: copyMenu
        property TextEdit owner
        property string value
        padding: 4
        onClosed: {
            owner = null
            value = ""
        }
        background: Rectangle {
            implicitWidth: 144
            color: Theme.panel
            border.color: Theme.line
            radius: Theme.radius
        }
        MenuItem {
            id: copyItem
            objectName: "copyMessageText"
            implicitHeight: 34
            leftPadding: 10
            contentItem: UiText { text: copyItem.text }
            background: Rectangle {
                color: copyItem.highlighted ? Theme.hover : "transparent"
                radius: 4
            }
            onTriggered: applicationController.copyToClipboard(copyMenu.value)
        }
    }

    Menu {
        id: conversationMenu
        property string targetId: ""
        property string targetTitle: ""
        property bool group: false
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
        MenuItem {
            id: analysisMenuItem
            objectName: "chatAnalysisAction"
            text: conversationMenu.group ? "群聊分析" : "聊天分析"
            implicitHeight: 34
            leftPadding: 10
            contentItem: UiText { text: analysisMenuItem.text }
            background: Rectangle { radius: 4; color: analysisMenuItem.highlighted ? Theme.hover : "transparent" }
            onTriggered: {
                if (root.messageController.openAnalysis(conversationMenu.targetId))
                    analysisDialog.open()
            }
        }
    }

    ChatAnalysisDialog {
        id: globalDialog
        objectName: "globalAnalysisDialog"
        globalMode: true
        analysis: root.messageController.globalAnalysis
        onInspect: (conversationId, range) => {
            if (root.messageController.openAnalysis(conversationId, range)) analysisDialog.open()
        }
    }

    ChatAnalysisDialog {
        id: analysisDialog
        analysis: root.messageController.analysis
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
                    IconButton {
                        objectName: "globalAnalysisAction"
                        glyph: "activity"
                        hint: "全局聊天分析"
                        enabled: !root.working && root.conversationCount > 0
                        onClicked: if (root.messageController.openGlobalAnalysis()) globalDialog.open()
                    }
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
                        objectName: "chatConversation" + index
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
                                conversationMenu.group = model.group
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
                    objectName: "messageThread"
                    currentIndex: -1
                    // Do not leave pending offscreen delegates tied to the previous thread.
                    cacheBuffer: 0
                    model: root.messageController.threadMessageModel
                    property bool positioned: false
                    property int anchorIndex: -1
                    property real anchorOffset: 0

                    function checkHistory() {
                        const controller = root.messageController
                        if (positioned && root.active && controller.hasOlderMessages
                                && !controller.pageLoading && !controller.pageError
                                && contentY - originY + topMargin < 180)
                            controller.loadOlderMessages()
                    }
                    function showLatest() {
                        if (!count)
                            return
                        forceLayout()
                        positionViewAtEnd()
                        const last = itemAtIndex(count - 1)
                        if (last)
                            contentY = Math.max(originY - topMargin, last.y + last.height + bottomMargin - height)
                        positioned = true
                        checkHistory()
                    }
                    onContentYChanged: checkHistory()
                    onHeightChanged: Qt.callLater(checkHistory)
                    Connections {
                        target: root.messageController
                        function onConversationChanged() {
                            copyMenu.close()
                            thread.positioned = false
                        }
                        function onThreadReady() { Qt.callLater(thread.showLatest) }
                        function onPrependingHistory(count) {
                            // A delegate's y is exact even when ListView estimates contentHeight.
                            thread.forceLayout()
                            const y = thread.contentY + thread.topMargin
                            let index = thread.indexAt(1, y)
                            if (index < 0)
                                index = thread.indexAt(1, y + thread.spacing + 1)
                            const item = thread.itemAtIndex(index)
                            thread.anchorIndex = item ? index + count : -1
                            thread.anchorOffset = item ? item.y - thread.contentY : 0
                        }
                        function onHistoryPrepended() {
                            if (thread.anchorIndex < 0)
                                return
                            thread.forceLayout()
                            if (!thread.itemAtIndex(thread.anchorIndex))
                                thread.positionViewAtIndex(thread.anchorIndex, ListView.Beginning)
                            const item = thread.itemAtIndex(thread.anchorIndex)
                            if (item && Math.abs(item.y - thread.contentY - thread.anchorOffset) > 0.5)
                                thread.contentY = item.y - thread.anchorOffset
                            thread.anchorIndex = -1
                        }
                    }
                    Button {
                        anchors.top: parent.top
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !!root.messageController.pageError
                        text: "消息加载失败，点击重试"
                        onClicked: root.messageController.loadOlderMessages()
                    }
                    delegate: Item {
                        id: entry
                        readonly property string senderName: model.outgoing ? "我"
                            : model.group ? (model.displayName || model.sender)
                            : model.conversationTitle
                        readonly property bool isSticker: model.kind === "emoticon"
                        readonly property int inset: 22 + senderAvatar.size + 10
                        width: thread.width
                        height: Math.max(senderAvatar.height, quote.visible ? quote.y + quote.height : bubble.y + bubble.height)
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
                            readonly property real maxWidth: Math.min(entry.width - entry.inset - 22, entry.width * 0.8)
                            readonly property bool showSticker: sticker.active && !!sticker.item && !sticker.item.failed
                            width: showSticker ? sticker.width : Math.min(maxWidth, body.implicitWidth + 26)
                            height: showSticker ? sticker.height : body.height + 18
                            x: model.outgoing ? entry.width - width - entry.inset : entry.inset
                            y: metadata.height + 6
                            radius: 8
                            color: showSticker ? "transparent" : model.outgoing ? Theme.outgoingBubble : Theme.panel
                            Loader {
                                id: sticker
                                active: entry.isSticker && model.stickerUrl.toString().length > 0
                                visible: bubble.showSticker
                                readonly property real scaleFactor: Math.min(156, bubble.maxWidth)
                                    / Math.max(1, model.stickerSize.width, model.stickerSize.height)
                                width: Math.max(1, Math.round(model.stickerSize.width * scaleFactor))
                                height: Math.max(1, Math.round(model.stickerSize.height * scaleFactor))
                                sourceComponent: model.stickerAnimated ? animatedSticker : staticSticker
                                Component {
                                    id: staticSticker
                                    Image {
                                        objectName: "staticStickerImage"
                                        readonly property bool failed: status === Image.Error
                                        source: model.stickerUrl
                                        asynchronous: true
                                        fillMode: Image.PreserveAspectFit
                                        sourceSize: Qt.size(sticker.width * 2, sticker.height * 2)
                                    }
                                }
                                Component {
                                    id: animatedSticker
                                    AnimatedImage {
                                        objectName: "animatedStickerImage"
                                        readonly property bool failed: status === Image.Error
                                        source: model.stickerUrl
                                        cache: false
                                        asynchronous: true
                                        playing: root.active && entry.y + entry.height > thread.contentY
                                                 && entry.y < thread.contentY + thread.height
                                        fillMode: Image.PreserveAspectFit
                                        sourceSize: Qt.size(sticker.width * 2, sticker.height * 2)
                                    }
                                }
                            }
                            MessageText {
                                id: body
                                objectName: entry.isSticker ? "stickerText" : "messageBody"
                                visible: !bubble.showSticker
                                topPadding: 2
                                bottomPadding: 2
                                x: 13; y: 9
                                width: Math.max(1, parent.width - 26)
                                text: model.content
                            }
                            CopyArea { editor: body; enabled: body.visible }
                        }
                        Item {
                            id: quote
                            visible: model.quoteText.length > 0
                            x: model.outgoing ? bubble.x + bubble.width - width : bubble.x
                            y: bubble.y + bubble.height + 6
                            width: Math.min(bubble.maxWidth, quoteLabel.implicitWidth + 10)
                            height: quoteLabel.height
                            Rectangle {
                                width: 2
                                height: parent.height
                                radius: 1
                                color: Theme.edge
                            }
                            UiText {
                                id: quoteLabel
                                objectName: model.outgoing ? "outgoingQuote" : "incomingQuote"
                                x: 10
                                width: Math.max(1, parent.width - x)
                                text: model.quoteAuthor ? model.quoteAuthor + "：" + model.quoteText : model.quoteText
                                color: Theme.muted
                                font.pixelSize: 12
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                visible: quoteEditor.selectionStart === quoteEditor.selectionEnd
                            }
                            // TextEdit supports selection but not maximumLineCount or elision.
                            MessageText {
                                id: quoteEditor
                                objectName: "quoteEditor"
                                anchors.fill: quoteLabel
                                text: quoteLabel.text
                                font: quoteLabel.font
                                color: quoteLabel.color
                                clip: true
                                opacity: quoteLabel.visible ? 0 : 1
                            }
                            CopyArea {
                                editor: quoteEditor
                                fullText: model.quoteText
                                isQuote: true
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
