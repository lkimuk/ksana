import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root

    property string iconSource: ""
    property bool active: false
    property bool child: false
    property string badgeText: ""
    property bool showChevron: false
    property bool chevronExpanded: false
    property bool collapsed: false

    Layout.fillWidth: true
    implicitHeight: collapsed ? 56 : (child ? 40 : 52)
    leftPadding: collapsed ? 0 : (child ? 50 : 22)
    rightPadding: collapsed ? 0 : 18
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    hoverEnabled: true
    ToolTip.text: root.text
    ToolTip.visible: root.collapsed && root.hovered
    ToolTip.delay: 450

    background: Rectangle {
        anchors.fill: parent
        radius: 0
        color: root.active ? "#56524d" : root.hovered ? "#4d4b48" : "transparent"
    }

    contentItem: Item {
        Image {
            visible: root.collapsed && root.iconSource.length > 0
            anchors.centerIn: parent
            source: root.iconSource
            sourceSize.width: 18
            sourceSize.height: 18
            width: 18
            height: 18
        }

        RowLayout {
            anchors.fill: parent
            visible: !root.collapsed
            spacing: root.child ? 0 : 12

        Image {
            visible: root.iconSource.length > 0
            source: root.iconSource
            sourceSize.width: 15
            sourceSize.height: 15
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            Layout.alignment: Qt.AlignVCenter
        }
        Text {
            text: root.text
            color: root.active ? "#ffffff" : "#e5e0d7"
            font.pixelSize: 13
            font.weight: root.active || !root.child ? Font.DemiBold : Font.Medium
            elide: Text.ElideRight
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
        }
        Rectangle {
            visible: root.badgeText.length > 0
            radius: 9
            implicitWidth: Math.max(28, badgeLabel.implicitWidth + 12)
            implicitHeight: 20
            color: "#5d5953"
            Layout.alignment: Qt.AlignVCenter
            Text {
                id: badgeLabel
                anchors.centerIn: parent
                text: root.badgeText
                color: "#f3f0e8"
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }
        Image {
            visible: root.showChevron
            source: root.chevronExpanded ? "qrc:/icons/nav-chevron-up.svg" : "qrc:/icons/nav-chevron-right.svg"
            sourceSize.width: 14
            sourceSize.height: 14
            Layout.preferredWidth: 14
            Layout.preferredHeight: 14
            Layout.alignment: Qt.AlignVCenter
        }
        }
    }
}
