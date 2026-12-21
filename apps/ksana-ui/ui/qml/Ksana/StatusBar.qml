import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    required property string status
    required property string version
    implicitHeight: 26
    color: Theme.chrome
    Rectangle { width: parent.width; height: 1; color: Theme.line }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 13
        anchors.rightMargin: 14
        spacing: 7
        Glyph { name: "pc"; size: 14; color: Theme.muted }
        UiText { text: root.status; color: Theme.secondary; font.pixelSize: 11; Layout.fillWidth: true }
        UiText { text: "Ksana  v" + root.version; color: Theme.muted; font.pixelSize: 11 }
    }
}
