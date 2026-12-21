import QtQuick
import QtQuick.Layouts

Item {
    id: root
    property string glyph: "box"
    property string title: ""
    property string detail: ""
    property string actionText: ""
    property string actionIcon: ""
    property bool actionEnabled: true
    signal actionRequested()
    anchors.fill: parent
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.max(0, Math.min(parent.width - 36, 340))
        spacing: 9
        Glyph { name: root.glyph; color: Theme.muted; size: 32; Layout.alignment: Qt.AlignHCenter; Layout.bottomMargin: 4; visible: root.height > 160 }
        UiText {
            text: root.title
            font.pixelSize: 15
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        UiText {
            visible: !!root.detail && root.height > 110
            text: root.detail
            font.pixelSize: 12
            color: Theme.muted
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            maximumLineCount: 3
            Layout.fillWidth: true
        }
        PrimaryButton {
            visible: !!root.actionText
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 7
            text: root.actionText
            glyph: root.actionIcon
            enabled: root.actionEnabled
            secondary: true
            onClicked: root.actionRequested()
        }
    }
}
