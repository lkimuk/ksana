import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    required property string activeView
    required property var accounts
    required property string selectedAccount
    required property bool accountBusy
    property bool collapsed: false
    signal viewRequested(string view)
    signal accountRequested(string accountId)
    color: Theme.sidebar
    clip: true
    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.line }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 9
        spacing: 4
        ComboBox {
            id: picker
            objectName: "accountPicker"
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            Layout.minimumWidth: 0
            Layout.preferredHeight: 54
            model: root.accounts
            currentIndex: root.accounts ? root.accounts.indexOf(root.selectedAccount) : -1
            enabled: count > 1 && !root.accountBusy
            hoverEnabled: true
            focusPolicy: Qt.StrongFocus
            Accessible.name: "微信账号：" + root.selectedAccount
            ToolTip.text: root.selectedAccount
            ToolTip.visible: hovered && !popup.visible && !!root.selectedAccount
            ToolTip.delay: 500
            onActivated: function(index) { root.accountRequested(textAt(index)) }
            padding: 0
            topInset: 0
            bottomInset: 0
            background: Rectangle {
                radius: 6
                color: picker.hovered && picker.enabled ? Theme.hover : "transparent"
                border.color: picker.visualFocus ? Theme.accent : "transparent"
            }
            indicator: Glyph {
                visible: !root.collapsed && picker.count > 1
                name: "expand"
                size: 15
                rotation: picker.popup.visible ? 180 : 0
                x: picker.width - 22
                y: (picker.height - height) / 2
            }
            contentItem: Item {
                Avatar {
                    x: root.collapsed ? (parent.width - width) / 2 : 6
                    anchors.verticalCenter: parent.verticalCenter
                    size: 34
                    label: root.selectedAccount.slice(-4)
                    symbol: root.selectedAccount ? "" : "person"
                    Accessible.name: root.selectedAccount
                }
                Column {
                    visible: !root.collapsed
                    x: 49
                    width: Math.max(0, parent.width - 74)
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 3
                    UiText { text: "微信账号"; font.pixelSize: 11; color: Theme.muted }
                    UiText { width: parent.width; text: root.selectedAccount || (root.accountBusy ? "正在读取…" : "未选择账号"); elide: Text.ElideMiddle; font.weight: Font.DemiBold }
                }
            }
            delegate: ItemDelegate {
                id: choice
                required property int index
                required property string modelData
                width: picker.popup.availableWidth
                height: 39
                highlighted: index === picker.highlightedIndex
                background: Rectangle { color: choice.highlighted ? Theme.hover : "transparent"; radius: 4 }
                contentItem: RowLayout {
                    Glyph { name: "check"; opacity: choice.modelData === root.selectedAccount ? 1 : 0; color: Theme.accent; size: 15 }
                    UiText { text: choice.modelData; elide: Text.ElideMiddle; Layout.fillWidth: true }
                }
            }
            popup: Popup {
                y: picker.height + 2
                width: 270
                height: Math.min(320, choices.contentHeight + 10)
                padding: 5
                contentItem: ListView {
                    id: choices
                    clip: true
                    model: picker.delegateModel
                    currentIndex: picker.highlightedIndex
                    ScrollIndicator.vertical: ScrollIndicator {}
                }
                background: Rectangle { color: Theme.panel; radius: 7; border.color: Theme.edge }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.margins: 6; implicitHeight: 1; color: Theme.line }
        SidebarItem { text: "数据概览"; glyph: "overview"; collapsed: root.collapsed; active: root.activeView === "overview"; onClicked: root.viewRequested("overview") }
        SidebarItem { text: "数据库解密"; glyph: "key"; collapsed: root.collapsed; active: root.activeView === "decrypt"; onClicked: root.viewRequested("decrypt") }
        UiText { visible: !root.collapsed; Layout.topMargin: 17; Layout.bottomMargin: 4; Layout.leftMargin: 12; text: "内容浏览"; font.pixelSize: 11; color: Theme.muted }
        SidebarItem { text: "消息"; glyph: "chat"; collapsed: root.collapsed; active: root.activeView === "messages"; onClicked: root.viewRequested("messages") }
        SidebarItem { text: "朋友圈"; glyph: "feed"; collapsed: root.collapsed; active: root.activeView === "moments"; onClicked: root.viewRequested("moments") }
        Item { Layout.fillHeight: true }
        Rectangle { Layout.fillWidth: true; Layout.margins: 6; implicitHeight: 1; color: Theme.line }
        SidebarItem { text: "设置"; glyph: "preferences"; collapsed: root.collapsed; active: root.activeView === "settings"; onClicked: root.viewRequested("settings") }
    }
}
