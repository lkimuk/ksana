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
    title: "Ksana"

    property string activeView: "overview"
    property string currentTheme: "dark"
    readonly property bool effectiveDarkTheme: currentTheme === "system"
                                                ? Qt.styleHints.colorScheme === Qt.Dark
                                                : currentTheme === "dark"
    readonly property color appBackground: effectiveDarkTheme ? "#141416" : "#f4f1e8"
    readonly property color panelColor: effectiveDarkTheme ? "#202024" : "#fffaf0"
    readonly property color borderColor: effectiveDarkTheme ? "#3b3a42" : "#ddd3bf"
    readonly property color textColor: effectiveDarkTheme ? "#f3f0e8" : "#1d1c19"
    readonly property color mutedTextColor: effectiveDarkTheme ? "#aaa6b4" : "#6b665f"
    readonly property color accentColor: "#d29a45"
    readonly property color warnColor: "#6fa8c9"

    color: appBackground
    Material.theme: effectiveDarkTheme ? Material.Dark : Material.Light
    Material.accent: accentColor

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

    RowLayout {
        anchors.fill: parent
        spacing: 0

        K.Sidebar {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: collapsed ? collapsedWidth : expandedWidth
            enabled: !controllers.database.busy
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

            Behavior on Layout.preferredWidth {
                NumberAnimation {
                    duration: 180
                    easing.type: Easing.OutCubic
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            K.WindowTitleBar {
                id: titleBar
                Layout.fillWidth: true
                targetWindow: mainWindow
                onSystemMenuRequested: function(globalPosition) {
                    windowChrome.showSystemMenu(mainWindow, globalPosition)
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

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

            K.StatusBar {
                Layout.fillWidth: true
                status: controllers.database.status
                version: appVersion
            }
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
        title: "Choose xwechat_files"
        onAccepted: controllers.database.discoverFromUrl(selectedFolder)
    }

    Component.onCompleted: {
        show()
        controllers.database.discoverDefault()
    }
}
