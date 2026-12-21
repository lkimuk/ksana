import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Panel {
    id: root
    required property var databaseController
    readonly property var groups: databaseController.storageSummaries
    property string expanded: ""
    title: "数据库分组"
    detail: groups.length + " 组  /  " + databaseController.databaseCount + " 个文件"
    readonly property var names: ({ message: "聊天消息", contact: "通讯录", sns: "朋友圈", head_image: "头像", emoticon: "表情", favorite: "收藏", bizchat: "企业会话", hardlink: "附件索引", general: "通用数据", session: "会话", biz: "公众号", media: "媒体", setting: "偏好设置", brand: "公众号", search: "搜索索引", wcfinder: "视频号" })
    readonly property var icons: ({ message: "chat", contact: "people", sns: "feed", head_image: "person", emoticon: "smile", favorite: "star", bizchat: "people", hardlink: "files", general: "stack", session: "chat", media: "picture", setting: "preferences", search: "search" })
    Connections {
        target: root.databaseController
        function onDatabasesChanged() { root.expanded = ""; groupsView.positionViewAtBeginning() }
    }
    ListView {
        id: groupsView
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        model: root.groups
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        delegate: Column {
            id: section
            required property var modelData
            readonly property string storage: modelData.storageName
            readonly property bool opened: root.expanded === storage
            width: groupsView.width - 8
            AbstractButton {
                id: groupButton
                width: parent.width
                height: 43
                padding: 7
                hoverEnabled: true
                Accessible.name: root.names[section.storage] || section.storage
                onClicked: root.expanded = section.opened ? "" : section.storage
                background: Rectangle { radius: 5; color: groupButton.hovered || groupButton.visualFocus ? Theme.hover : section.opened ? Theme.selected : "transparent" }
                contentItem: RowLayout {
                    spacing: 11
                    Glyph { name: root.icons[section.storage] || "store"; size: 17; color: Theme.accent }
                    UiText { text: root.names[section.storage] || section.storage; Layout.maximumWidth: section.width * 0.42 }
                    UiText { text: root.names[section.storage] ? section.storage : ""; font.family: Theme.mono; font.pixelSize: 12; color: Theme.muted; Layout.fillWidth: true }
                    UiText { text: section.modelData.databaseCount; color: Theme.secondary; font.pixelSize: 13 }
                    Glyph { name: "next"; size: 13; rotation: section.opened ? 90 : 0; color: Theme.muted }
                }
            }
            Repeater {
                model: section.opened ? root.databaseController.databasePathsForStorage(section.storage) : []
                delegate: DatabaseRow {
                    required property string modelData
                    width: section.width
                    path: modelData
                }
            }
            Rectangle { height: 1; width: parent.width; color: Theme.line }
        }
        EmptyStatePanel {
            visible: groupsView.count === 0
            glyph: "store"
            title: root.databaseController.busy ? "正在读取…" : "未发现数据库"
            detail: "请检查微信数据目录是否正确。"
        }
    }
}
