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
    property bool autoPrepareAttempted: false
    property bool existingArtifactsChecked: false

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
        if (root.hasDecryptedArtifacts) {
            root.useDecryptedArtifacts(true)
            return
        }
        if (root.hasDiscoveredDatabases && !root.existingArtifactsChecked && root.decryptionController) {
            root.existingArtifactsChecked = true
            if (root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths())) {
                root.useDecryptedArtifacts(true)
                return
            }
        }
        if (root.hasDiscoveredDatabases && !root.decryptionBusy && !root.autoPrepareAttempted) {
            root.decryptDiscoveredFromMessages()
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
        if (messagePath.length > 0) {
            root.messageController.messageDbPath = messagePath
        }
        if (contactsPath.length > 0) {
            root.messageController.contactsDbPath = contactsPath
        }
        if (headImagesPath.length > 0) {
            root.messageController.headImagesDbPath = headImagesPath
        }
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
        root.autoPrepareAttempted = true
        root.autoUseArtifactsAfterDecrypt = true
        root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
    }

    function refreshMessages() {
        root.autoPrepareAttempted = false
        root.existingArtifactsChecked = false
        if (root.messageController) {
            root.messageController.clear()
        }
        if (root.hasDecryptedArtifacts
            || (root.decryptionController
                && root.hasDatabaseController
                && root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths()))) {
            root.useDecryptedArtifacts(true)
        } else {
            root.decryptDiscoveredFromMessages()
        }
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

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 18
        color: "#202024"
        radius: 8
        clip: true

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 326
                Layout.fillHeight: true
                color: "#1a1a1e"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 56
                    Layout.leftMargin: 14
                    Layout.rightMargin: 10
                    spacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: "Messages"
                            color: "#f3f0e8"
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Text {
                            text: root.conversationCount > 0
                                  ? root.conversationCount + " conversations"
                                  : root.messageController && root.messageController.busy
                                    ? root.messageController.status
                                    : root.decryptionBusy && root.decryptionController
                                      ? root.decryptionController.status
                                      : "Waiting for messages"
                            color: "#8d8995"
                            font.pixelSize: 11
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    IconButton {
                        iconSource: "qrc:/icons/refresh.svg"
                        ToolTip.text: "Refresh messages"
                        ToolTip.visible: hovered
                        enabled: root.decryptionController !== null && root.decryptionController !== undefined
                                 && !root.decryptionBusy
                                 && root.hasDiscoveredDatabases
                        onClicked: root.refreshMessages()
                    }

                    IconButton {
                        visible: !root.hasDecryptedArtifacts && !root.decryptionBusy
                        iconSource: "qrc:/icons/shield.svg"
                        ToolTip.text: "Decrypt databases"
                        ToolTip.visible: hovered
                        enabled: root.messageController !== null && root.messageController !== undefined
                                 && root.decryptionController !== null && root.decryptionController !== undefined
                                 && root.hasDiscoveredDatabases
                        onClicked: root.decryptDiscoveredFromMessages()
                    }

                    IconButton {
                        visible: root.hasMessagePath
                        iconSource: "qrc:/icons/message.svg"
                        ToolTip.text: "Load messages"
                        ToolTip.visible: hovered
                        enabled: root.messageController !== null && root.messageController !== undefined
                                 && !root.messageController.busy
                                 && root.hasMessagePath
                        onClicked: {
                            root.applySelfUsername()
                            root.messageController.loadMessages()
                        }
                    }
                }

                ListView {
                    id: conversationList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.messageController ? root.messageController.conversationModel : null

                    delegate: Rectangle {
                        id: conversationRow

                        readonly property bool selected: root.messageController
                                                         && root.messageController.selectedConversationId === model.conversationId

                        width: conversationList.width
                        height: 72
                        color: selected ? "#242c3a" : conversationMouse.containsMouse ? "#202127" : "transparent"

                        Rectangle {
                            visible: conversationRow.selected
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: 3
                            color: "#d29a45"
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 12
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 40
                                Layout.preferredHeight: 40
                                radius: 20
                                color: model.group ? "#2a3b50" : "#303033"

                                Text {
                                    anchors.centerIn: parent
                                    text: model.group ? "群" : model.title.length > 0 ? model.title.charAt(0).toUpperCase() : "#"
                                    color: "#f3f0e8"
                                    font.pixelSize: model.group ? 12 : 16
                                    font.weight: Font.DemiBold
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 5

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        text: model.title
                                        color: "#f3f0e8"
                                        font.pixelSize: 13
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        text: root.shortTime(model.lastTime)
                                        color: "#7d7984"
                                        font.pixelSize: 10
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Text {
                                        visible: model.group
                                        text: "Group"
                                        color: "#9fb9d1"
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                    }

                                    Text {
                                        text: model.preview
                                        color: "#aaa6b4"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                        maximumLineCount: 1
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        visible: model.messageCount > 0
                                        text: model.messageCount
                                        color: "#66616c"
                                        font.pixelSize: 10
                                    }
                                }
                            }
                        }

                        MouseArea {
                            id: conversationMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.messageController.selectConversation(model.conversationId)
                        }
                    }

                    EmptyStatePanel {
                        visible: conversationList.count === 0
                        title: root.messageController && root.messageController.busy
                               ? "Loading messages"
                               : root.decryptionBusy
                                 ? "Decrypting messages"
                                 : "No conversations"
                        detail: root.decryptionBusy
                                ? (root.decryptionController ? root.decryptionController.status : "")
                                : root.messageController ? root.messageController.status : ""
                    }
                }
            }
        }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#202024"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 58
                    color: "#202024"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 18
                        anchors.rightMargin: 14
                        spacing: 12

                        Rectangle {
                            visible: root.hasSelectedConversation
                            Layout.preferredWidth: 38
                            Layout.preferredHeight: 38
                            radius: 19
                            color: root.messageController && root.messageController.selectedConversationGroup ? "#2a3b50" : "#303033"

                            Text {
                                anchors.centerIn: parent
                                text: root.messageController && root.messageController.selectedConversationGroup
                                      ? "群"
                                      : root.messageController && root.messageController.selectedConversationTitle.length > 0
                                        ? root.messageController.selectedConversationTitle.charAt(0).toUpperCase()
                                        : "#"
                                color: "#f3f0e8"
                                font.pixelSize: root.messageController && root.messageController.selectedConversationGroup ? 12 : 16
                                font.weight: Font.DemiBold
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            Text {
                                text: root.hasSelectedConversation
                                      ? root.messageController.selectedConversationTitle
                                      : "Select a conversation"
                                color: "#f3f0e8"
                                font.pixelSize: 15
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Text {
                                text: root.hasSelectedConversation
                                      ? (root.messageController.selectedConversationGroup ? "Group" : "Contact")
                                        + " · " + root.messageController.selectedConversationMessageCount + " messages"
                                      : root.conversationCount > 0
                                        ? "Choose a contact or group on the left"
                                        : root.decryptionBusy && root.decryptionController
                                          ? root.decryptionController.status
                                          : root.messageController ? root.messageController.status : ""
                                color: "#9a96a2"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        Text {
                            visible: root.messageCount > 0
                            text: root.messageCount + " total"
                            color: "#716d78"
                            font.pixelSize: 11
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: "#2c2b32"
                }

                ListView {
                    id: threadList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
                    topMargin: 16
                    bottomMargin: 18
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.messageController ? root.messageController.threadMessageModel : null

                    onCountChanged: Qt.callLater(positionViewAtEnd)

                    delegate: Item {
                        id: messageItem

                        readonly property bool outgoing: model.outgoing
                        readonly property int bubbleMaxWidth: Math.max(280, Math.floor(threadList.width * 0.62))

                        width: threadList.width
                        height: messageBubble.height + 6

                        Rectangle {
                            id: messageBubble

                            width: Math.min(messageItem.bubbleMaxWidth, Math.max(210, contentColumn.implicitWidth + 26))
                            height: contentColumn.implicitHeight + 16
                            x: messageItem.outgoing ? parent.width - width - 18 : 18
                            radius: 8
                            color: messageItem.outgoing ? "#314260" : "#28272d"

                            ColumnLayout {
                                id: contentColumn

                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 10
                                spacing: 6

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Text {
                                        visible: model.group && !messageItem.outgoing
                                        text: model.displayName.length > 0 ? model.displayName : model.sender
                                        color: "#d29a45"
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Item {
                                        visible: !(model.group && !messageItem.outgoing)
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        text: root.shortTime(model.createTime)
                                        color: messageItem.outgoing ? "#bac8dd" : "#8d8995"
                                        font.pixelSize: 10
                                    }

                                    Text {
                                        visible: messageItem.outgoing
                                        text: "我"
                                        color: "#f3d59a"
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                    }
                                }

                                Text {
                                    text: model.content
                                    color: "#f3f0e8"
                                    font.pixelSize: 13
                                    lineHeight: 1.2
                                    wrapMode: Text.Wrap
                                    maximumLineCount: 12
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }

                    EmptyStatePanel {
                        visible: threadList.count === 0
                        title: root.messageController && root.messageController.busy
                               ? "Loading messages"
                               : root.decryptionBusy
                                 ? "Decrypting message databases"
                                 : root.conversationCount > 0
                                   ? "Select a conversation"
                                   : !root.hasDecryptedArtifacts
                                     ? "Preparing messages"
                                     : root.hasMessagePath ? "No messages loaded" : "Choose a message sqlite"
                        detail: root.decryptionBusy
                                ? (root.decryptionController ? root.decryptionController.status : "")
                                : !root.hasDecryptedArtifacts
                                  ? (root.hasDiscoveredDatabases
                                     ? "Using cached artifacts first, then decrypting only when needed."
                                     : "Discover WeChat databases first.")
                                  : root.hasMessagePath
                                    ? (root.messageController ? root.messageController.status : "")
                                    : "Waiting for decrypted sqlite artifacts."
                        actionText: !root.hasDecryptedArtifacts
                                    ? (root.hasDiscoveredDatabases ? (root.decryptionBusy ? "Decrypting" : "Decrypt now") : "Open decrypt")
                                    : root.hasMessagePath && root.messageController && !root.messageController.busy ? "Load messages" : ""
                        actionIcon: !root.hasDecryptedArtifacts ? "qrc:/icons/shield.svg" : "qrc:/icons/message.svg"
                        actionEnabled: !root.decryptionBusy
                        onActionRequested: {
                            if (!root.hasDecryptedArtifacts) {
                                root.hasDiscoveredDatabases ? root.decryptDiscoveredFromMessages() : root.openViewRequested("decrypt")
                            } else if (root.messageController && root.hasMessagePath) {
                                root.applySelfUsername()
                                root.messageController.loadMessages()
                            }
                        }
                    }
                }
            }
            }
        }
    }
}
