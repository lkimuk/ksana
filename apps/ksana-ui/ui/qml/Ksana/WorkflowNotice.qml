import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    property string detail: ""
    property string tone: "neutral"

    implicitHeight: noticeLayout.implicitHeight + 22
    radius: 8
    color: tone === "warning" ? "#2b241a" : "#1f2228"
    border.color: tone === "warning" ? "#7a5930" : "#3b4350"

    RowLayout {
        id: noticeLayout
        anchors.fill: parent
        anchors.margins: 11
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: 5
            radius: 4
            color: root.tone === "warning" ? "#d29a45" : "#6fa8c9"
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            Text {
                text: root.title
                color: "#f3f0e8"
                font.pixelSize: 13
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Text {
                visible: root.detail.length > 0
                text: root.detail
                color: "#bcb6c6"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }
}
