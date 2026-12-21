import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ColumnLayout {
    id: root
    property string label: ""
    property string value: ""
    property string placeholder: ""
    property bool secret: false
    property string pickerMode: ""
    property string dialogTitle: label
    property var nameFilters: ["SQLite 数据库 (*.sqlite *.db)", "所有文件 (*)"]
    signal valueEdited(string value)
    spacing: 6
    Layout.fillWidth: true
    UiText { text: root.label; font.pixelSize: 12; color: Theme.secondary; Layout.fillWidth: true }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 35
        color: Theme.field
        border.color: input.activeFocus ? Theme.mark : Theme.edge
        radius: 5
        TextField {
            id: input
            anchors.fill: parent
            anchors.rightMargin: browse.visible ? 36 : 0
            text: root.value
            placeholderText: root.placeholder
            echoMode: root.secret ? TextInput.Password : TextInput.Normal
            selectByMouse: true
            Accessible.name: root.label
            color: activeFocus || !text ? Theme.ink : "transparent"
            placeholderTextColor: Theme.muted
            selectedTextColor: Theme.ink
            selectionColor: Theme.selected
            font.pixelSize: 12
            leftPadding: 10
            rightPadding: 5
            topPadding: 0
            bottomPadding: 0
            verticalAlignment: TextInput.AlignVCenter
            background: null
            onEditingFinished: if (root.value !== text) root.valueEdited(text)
        }
        UiText {
            visible: !input.activeFocus && !!input.text
            anchors.fill: input
            anchors.leftMargin: 10
            anchors.rightMargin: 5
            font.pixelSize: 12
            text: input.displayText
            elide: Text.ElideMiddle
            HoverHandler { id: hover }
            ToolTip.visible: !root.secret && truncated && hover.hovered
            ToolTip.delay: 550
            ToolTip.text: root.secret ? "" : input.text
        }
        IconButton {
            id: browse
            anchors.right: parent.right
            anchors.rightMargin: 2
            anchors.verticalCenter: parent.verticalCenter
            visible: !!root.pickerMode
            glyph: "files"
            hint: root.pickerMode === "folder" ? "选择文件夹" : "选择文件"
            onClicked: root.pickerMode === "folder" ? folderDialog.open() : fileDialog.open()
        }
    }
    FileDialog {
        id: fileDialog
        title: root.dialogTitle
        nameFilters: root.nameFilters
        onAccepted: root.valueEdited(applicationController.localPathFromUrl(selectedFile))
    }
    FolderDialog {
        id: folderDialog
        title: root.dialogTitle
        onAccepted: root.valueEdited(applicationController.localPathFromUrl(selectedFolder))
    }
}
