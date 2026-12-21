import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var decryptionController
    required property var messageController
    required property var momentController
    required property var imageRecoveryController

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.margin
        spacing: 15
        PageHeader { title: "设置"; detail: "外观与本地存储" }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                width: scroll.availableWidth - 10
                spacing: 14
                Panel {
                    Layout.fillWidth: true
                    title: "界面主题"
                    detail: "自动记住选择"
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 9
                        Repeater {
                            model: [{key: "light", title: "浅色", icon: "sun"}, {key: "dark", title: "深色", icon: "moon"}, {key: "system", title: "跟随系统", icon: "pc"}]
                            delegate: AbstractButton {
                                id: option
                                required property var modelData
                                readonly property bool chosen: Theme.mode === modelData.key
                                text: modelData.title
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                implicitHeight: 42
                                hoverEnabled: true
                                onClicked: Theme.mode = modelData.key
                                background: Rectangle {
                                    color: option.chosen ? Theme.selected : option.hovered ? Theme.hover : Theme.field
                                    border.color: option.chosen || option.visualFocus ? Theme.mark : Theme.line
                                    radius: 6
                                }
                                contentItem: RowLayout {
                                    spacing: 9
                                    Glyph { name: option.modelData.icon; color: option.chosen ? Theme.accent : Theme.secondary; Layout.leftMargin: 10 }
                                    UiText { text: option.text; Layout.fillWidth: true }
                                    Glyph { name: "check"; size: 15; visible: option.chosen; color: Theme.accent; Layout.rightMargin: 12 }
                                }
                            }
                        }
                    }
                }
                Panel {
                    Layout.fillWidth: true
                    title: "存储位置"
                    detail: "数据库、快照、头像和朋友圈媒体按账号分目录保存"
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 14
                        WorkflowField {
                            label: "数据库输出根目录"
                            value: root.decryptionController.outputDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.decryptionController.outputDir = value }
                        }
                        WorkflowField {
                            label: "快照根目录"
                            value: root.decryptionController.snapshotDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.decryptionController.snapshotDir = value }
                        }
                        WorkflowField {
                            label: "头像根目录"
                            value: root.messageController.avatarOutputDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.messageController.avatarOutputDir = value }
                        }
                        WorkflowField {
                            label: "朋友圈媒体根目录"
                            value: root.momentController.mediaOutputDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.momentController.mediaOutputDir = value }
                        }
                        WorkflowField {
                            label: "图片恢复目录"
                            value: root.imageRecoveryController.outputDir
                            pickerMode: "folder"
                            onValueEdited: function(value) { root.imageRecoveryController.outputDir = value }
                        }
                    }
                }
                UiText { text: "目录更改仅在本次运行中生效，不会移动已有文件。"; color: Theme.muted; font.pixelSize: 12; Layout.fillWidth: true }
            }
        }
    }
}
