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
        if (root.hasDecryptedArtifacts && root.useDecryptedArtifacts(true)) {
            return
        }
        if (root.hasDiscoveredDatabases && !root.existingArtifactsChecked && root.decryptionController) {
            root.existingArtifactsChecked = true
            if (root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths())
                && root.useDecryptedArtifacts(true)) {
                return
            }
        }
        if (root.hasDiscoveredDatabases && !root.decryptionBusy && !root.autoPrepareAttempted) {
            root.decryptDiscoveredFromMoments()
        }
    }

    function useDecryptedArtifacts(autoLoad) {
        if (!root.momentController || !root.decryptionController) {
            return false
        }
        const snsPath = root.decryptionController.artifactPathForRole("moments")
        if (snsPath.length <= 0) {
            return false
        }
        root.momentController.snsDbPath = snsPath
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
        root.autoPrepareAttempted = true
        root.autoUseArtifactsAfterDecrypt = true
        root.decryptionController.decryptDatabases(root.databaseController.databasePaths())
    }

    function refreshMoments() {
        root.autoPrepareAttempted = false
        root.existingArtifactsChecked = false
        if (root.momentController) {
            root.momentController.clear()
        }
        if (root.hasDecryptedArtifacts && root.useDecryptedArtifacts(true)) {
            return
        }
        if (root.decryptionController
            && root.hasDatabaseController
            && root.decryptionController.loadExistingArtifacts(root.databaseController.databasePaths())
            && root.useDecryptedArtifacts(true)) {
            return
        }
        root.decryptDiscoveredFromMoments()
    }

    Connections {
        target: root.decryptionController
        function onSummaryChanged() {
            if (!root.autoUseArtifactsAfterDecrypt || !root.decryptionController || root.decryptionController.busy) {
                return
            }
            root.autoUseArtifactsAfterDecrypt = false
            if (!root.useDecryptedArtifacts(true) && root.hasDiscoveredDatabases && !root.autoPrepareAttempted) {
                root.decryptDiscoveredFromMoments()
            }
        }
    }

    Connections {
        target: root.databaseController
        function onDatabasesChanged() {
            if (root.active) {
                root.ensureMomentsReady()
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#141416"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    text: "Moments"
                    color: "#f3f0e8"
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                }

                Text {
                    text: root.momentController && root.momentController.busy
                          ? root.momentController.status
                          : root.decryptionBusy && root.decryptionController
                            ? root.decryptionController.status
                            : root.postCount > 0
                              ? root.postCount + " posts"
                              : root.momentController ? root.momentController.status : ""
                    color: "#aaa6b4"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            IconButton {
                iconSource: "qrc:/icons/refresh.svg"
                ToolTip.text: "Refresh moments"
                ToolTip.visible: hovered
                enabled: root.decryptionController !== null && root.decryptionController !== undefined
                         && !root.decryptionBusy
                         && root.hasDiscoveredDatabases
                onClicked: root.refreshMoments()
            }

            IconButton {
                visible: !root.hasDecryptedArtifacts && !root.decryptionBusy
                iconSource: "qrc:/icons/shield.svg"
                ToolTip.text: "Decrypt sns database"
                ToolTip.visible: hovered
                enabled: root.momentController !== null && root.momentController !== undefined
                         && root.decryptionController !== null && root.decryptionController !== undefined
                         && root.hasDiscoveredDatabases
                onClicked: root.decryptDiscoveredFromMoments()
            }

            IconButton {
                visible: root.hasSnsPath
                iconSource: "qrc:/icons/moments.svg"
                ToolTip.text: "Load moments"
                ToolTip.visible: hovered
                enabled: root.momentController !== null && root.momentController !== undefined
                         && !root.momentController.busy
                         && root.hasSnsPath
                onClicked: root.momentController.loadMoments()
            }

            IconButton {
                visible: root.postCount > 0
                iconSource: "qrc:/icons/folder-open.svg"
                ToolTip.text: "Download media"
                ToolTip.visible: hovered
                enabled: root.momentController !== null && root.momentController !== undefined
                         && !root.momentController.busy
                         && root.postCount > 0
                onClicked: root.momentController.downloadMedia()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#202024"
            radius: 8
            clip: true

            RowLayout {
                anchors.fill: parent
                spacing: 0

                ListView {
                    id: momentList

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 10
                    topMargin: 12
                    bottomMargin: 14
                    leftMargin: 12
                    rightMargin: 12
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.momentController ? root.momentController.momentModel : null

                    delegate: Rectangle {
                        width: momentList.width - momentList.leftMargin - momentList.rightMargin
                        height: Math.max(88, contentColumn.implicitHeight + 22)
                        radius: 8
                        color: "#28272d"

                        ColumnLayout {
                            id: contentColumn

                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 11
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Rectangle {
                                    Layout.preferredWidth: 34
                                    Layout.preferredHeight: 34
                                    radius: 17
                                    color: "#303033"

                                    Text {
                                        anchors.centerIn: parent
                                        text: model.nickname.length > 0
                                              ? model.nickname.charAt(0).toUpperCase()
                                              : model.username.length > 0 ? model.username.charAt(0).toUpperCase() : "#"
                                        color: "#f3f0e8"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Text {
                                        text: model.nickname.length > 0 ? model.nickname : model.username
                                        color: "#f3f0e8"
                                        font.pixelSize: 13
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        text: model.location.length > 0
                                              ? model.createTime + " · " + model.location
                                              : model.createTime
                                        color: "#8d8995"
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            Text {
                                text: model.content.length > 0 ? model.content : "[无文字内容]"
                                color: "#d8d3df"
                                font.pixelSize: 13
                                lineHeight: 1.18
                                wrapMode: Text.Wrap
                                maximumLineCount: 5
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            Text {
                                text: "media " + model.mediaCount + " · likes " + model.likeCount + " · comments " + model.commentCount
                                color: "#96919f"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }

                    EmptyStatePanel {
                        visible: momentList.count === 0
                        title: root.momentController && root.momentController.busy
                               ? "Loading moments"
                               : root.decryptionBusy
                                 ? "Decrypting sns database"
                                 : !root.hasDecryptedArtifacts && !root.hasSnsPath
                                   ? "Preparing Moments"
                                   : root.hasSnsPath ? "No moments loaded" : "No sns sqlite"
                        detail: root.decryptionBusy
                                ? (root.decryptionController ? root.decryptionController.status : "")
                                : !root.hasDecryptedArtifacts && !root.hasSnsPath
                                  ? (root.hasDiscoveredDatabases
                                     ? "Using cached sqlite first, then decrypting only when needed."
                                     : "Discover WeChat databases first.")
                                  : root.momentController ? root.momentController.status : ""
                        actionText: !root.hasSnsPath
                                    ? (root.hasDiscoveredDatabases ? (root.decryptionBusy ? "Decrypting" : "Decrypt now") : "Open decrypt")
                                    : root.momentController && !root.momentController.busy ? "Load moments" : ""
                        actionIcon: !root.hasSnsPath ? "qrc:/icons/shield.svg" : "qrc:/icons/moments.svg"
                        actionEnabled: !root.decryptionBusy
                        onActionRequested: {
                            if (!root.hasSnsPath) {
                                root.hasDiscoveredDatabases ? root.decryptDiscoveredFromMoments()
                                                            : root.openViewRequested("decrypt")
                            } else if (root.momentController) {
                                root.momentController.loadMoments()
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2c2b32"
                }

                Rectangle {
                    Layout.preferredWidth: 330
                    Layout.fillHeight: true
                    color: "#1a1a1e"

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 52
                            Layout.leftMargin: 14
                            Layout.rightMargin: 12
                            spacing: 8

                            Text {
                                text: "Media"
                                color: "#f3f0e8"
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                Layout.fillWidth: true
                            }

                            Text {
                                text: root.postCount > 0 ? "posts " + root.postCount : ""
                                color: "#8d8995"
                                font.pixelSize: 10
                            }
                        }

                        ArtifactListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.margins: 12
                            model: root.momentController ? root.momentController.mediaModel : null
                            emptyText: root.postCount > 0 ? "Click download media" : "No media downloads yet"
                        }
                    }
                }
            }
        }
    }
}
