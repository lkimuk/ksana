import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQml
import Ksana as K

ApplicationWindow {
    id: mainWindow
    width: 1220
    height: 780
    minimumWidth: 980
    minimumHeight: 620
    visible: false
    flags: Qt.Window
           | Qt.FramelessWindowHint
           | Qt.WindowSystemMenuHint
           | Qt.WindowMinimizeButtonHint
           | Qt.WindowMaximizeButtonHint
           | Qt.WindowCloseButtonHint
    title: "刹那"

    property string activeView: "overview"
    color: K.Theme.page
    font.family: K.Theme.family
    font.pixelSize: 13
    Material.theme: K.Theme.dark ? Material.Dark : Material.Light
    Material.accent: K.Theme.mark
    Material.foreground: K.Theme.ink
    Material.background: K.Theme.panel

    QtObject {
        id: controllers
        readonly property var database: databaseController
        readonly property var decryption: decryptionController
        readonly property var messages: messageController
        readonly property var moments: momentController
        readonly property var images: imageRecoveryController
        readonly property bool accountBusy: database.busy || decryption.busy || messages.busy
                                            || moments.busy || images.busy
    }

    K.WorkflowStatus {
        id: taskStatus
        objectName: "taskStatus"
        controller: controllers.decryption
        database: controllers.database
        stageCode: controllers.decryption.keyStatus
        version: appVersion
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        K.WindowTitleBar {
            id: titleBar
            Layout.fillWidth: true
            targetWindow: mainWindow
            collapsed: sidebar.collapsed
            onToggleSidebar: sidebar.collapsed = !sidebar.collapsed
            onSystemMenuRequested: function(position) { windowChrome.showSystemMenu(mainWindow, position) }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            K.Sidebar {
                id: sidebar
                Layout.fillHeight: true
                enabled: !controllers.database.busy
                Layout.preferredWidth: collapsed ? 58 : 210
                activeView: mainWindow.activeView
                accounts: controllers.database.accountIds
                selectedAccount: controllers.database.selectedAccount
                accountBusy: controllers.accountBusy
                onAccountRequested: function(accountId) {
                    if (!controllers.accountBusy)
                        controllers.database.selectAccount(accountId)
                }
                onViewRequested: function(view) {
                    mainWindow.activeView = view
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0
                K.WorkflowNotice {
                    objectName: "taskNotice"
                    Layout.fillWidth: true
                    Layout.leftMargin: K.Theme.margin
                    Layout.rightMargin: K.Theme.margin
                    Layout.topMargin: 12
                    visible: taskStatus.hasRun && (mainWindow.activeView === "overview" || mainWindow.activeView === "decrypt")
                    task: taskStatus
                    offerDetails: mainWindow.activeView !== "decrypt" || !decryptionPage.failuresOnly
                    onFailuresRequested: {
                        mainWindow.activeView = "decrypt"
                        decryptionPage.showFailures()
                    }
                    onCopyRequested: function(summary) { applicationController.copyToClipboard(summary) }
                }
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    enabled: !controllers.database.busy

                    K.OverviewPage {
                        accountBusy: controllers.accountBusy
                        anchors.fill: parent
                        visible: activeView === "overview"
                        databaseController: controllers.database
                        decryptionController: controllers.decryption
                        onDiscoverDefaultRequested: controllers.database.discoverFromRoot(controllers.database.rootPath)
                        onChooseRootRequested: rootFolderDialog.open()
                        onOpenViewRequested: function(view) {
                            mainWindow.activeView = view
                        }
                    }

                    K.DecryptionPage {
                        id: decryptionPage
                        task: taskStatus
                        anchors.fill: parent
                        visible: activeView === "decrypt"
                        databaseController: controllers.database
                        decryptionController: controllers.decryption
                    }

                    K.MessagesPage {
                        anchors.fill: parent
                        visible: activeView === "messages"
                        active: activeView === "messages"
                        databaseController: controllers.database
                        decryptionController: controllers.decryption
                        messageController: controllers.messages
                        onOpenViewRequested: function(view) {
                            mainWindow.activeView = view
                        }
                    }

                    K.MomentsPage {
                        anchors.fill: parent
                        visible: activeView === "moments"
                        active: activeView === "moments"
                        databaseController: controllers.database
                        decryptionController: controllers.decryption
                        momentController: controllers.moments
                        onOpenViewRequested: function(view) {
                            mainWindow.activeView = view
                        }
                    }

                    K.SettingsPage {
                        anchors.fill: parent
                        visible: activeView === "settings"
                        decryptionController: controllers.decryption
                        messageController: controllers.messages
                        momentController: controllers.moments
                        imageRecoveryController: controllers.images
                    }
                }
            }

        }
        K.StatusBar {
            Layout.fillWidth: true
            status: controllers.database.busy ? "正在扫描本地数据…"
                  : taskStatus.running ? taskStatus.summary
                  : controllers.messages.busy ? "正在加载消息…"
                  : controllers.moments.busy ? "正在处理朋友圈数据…"
                  : taskStatus.hasRun ? "最近一次  ·  " + taskStatus.summary + "  ·  " + taskStatus.stamp
                  : controllers.database.hasDatabases ? "本地数据    /    " + controllers.database.databaseCount + " 个数据库    /    " + controllers.decryption.decryptedCount + " 个可用"
                  : "未找到本地数据"
            version: appVersion
        }
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.TopEdge | Qt.LeftEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeFDiagCursor
        width: 8
        height: 8
        anchors.left: parent.left
        anchors.top: parent.top
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.TopEdge | Qt.RightEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeBDiagCursor
        width: 8
        height: 8
        anchors.right: parent.right
        anchors.top: parent.top
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.BottomEdge | Qt.LeftEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeBDiagCursor
        width: 8
        height: 8
        anchors.left: parent.left
        anchors.bottom: parent.bottom
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.BottomEdge | Qt.RightEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeFDiagCursor
        width: 8
        height: 8
        anchors.right: parent.right
        anchors.bottom: parent.bottom
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.LeftEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeHorCursor
        width: 5
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 8
        anchors.bottomMargin: 8
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.RightEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeHorCursor
        width: 5
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 8
        anchors.bottomMargin: 8
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.TopEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeVerCursor
        height: 5
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 8
        anchors.rightMargin: 8
    }

    K.WindowResizeHandle {
        targetWindow: mainWindow
        edges: Qt.BottomEdge
        maximized: titleBar.maximized
        cursorShape: Qt.SizeVerCursor
        height: 5
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
    }

    FolderDialog {
        id: rootFolderDialog
        title: "选择微信数据根目录（xwechat_files）"
        onAccepted: controllers.database.discoverFromUrl(selectedFolder)
    }

    Component.onCompleted: {
        show()
        controllers.database.discoverDefault()
    }
}
