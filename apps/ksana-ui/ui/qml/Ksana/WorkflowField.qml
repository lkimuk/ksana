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
    property var nameFilters: ["SQLite databases (*.sqlite *.db)", "All files (*)"]

    signal valueEdited(string value)

    spacing: 5
    Layout.fillWidth: true

    Text {
        text: root.label
        color: "#aaa6b4"
        font.pixelSize: 11
        font.weight: Font.DemiBold
        Layout.fillWidth: true
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 6

        TextField {
            id: input
            text: root.value
            placeholderText: root.placeholder
            echoMode: root.secret ? TextInput.Password : TextInput.Normal
            selectByMouse: true
            color: "#f3f0e8"
            placeholderTextColor: "#716d7a"
            font.pixelSize: 12
            Layout.fillWidth: true
            background: Rectangle {
                radius: 6
                color: "#18181c"
                border.color: input.activeFocus ? "#d29a45" : "#3b3a42"
            }
            onEditingFinished: root.valueEdited(text)
        }

        IconButton {
            visible: root.pickerMode.length > 0
            iconSource: "qrc:/icons/folder-open.svg"
            ToolTip.text: root.pickerMode === "folder" ? "Choose folder" : "Choose file"
            ToolTip.visible: hovered
            onClicked: {
                if (root.pickerMode === "folder") {
                    folderDialog.open()
                } else {
                    fileDialog.open()
                }
            }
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
