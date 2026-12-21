import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    property string title: ""
    property string detail: ""
    property string tone: "neutral"
    implicitHeight: line.implicitHeight + 20
    color: Theme.field
    radius: 5
    RowLayout {
        id: line
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 11 }
        spacing: 9
        Glyph { name: "info"; color: root.tone === "warning" ? Theme.warning : Theme.accent; Layout.alignment: Qt.AlignTop }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            UiText { text: root.title; Layout.fillWidth: true; wrapMode: Text.Wrap; maximumLineCount: 3; font.pixelSize: 12 }
            UiText { text: root.detail; visible: !!text; Layout.fillWidth: true; wrapMode: Text.Wrap; maximumLineCount: 3; font.pixelSize: 12; color: Theme.secondary }
        }
    }
}
