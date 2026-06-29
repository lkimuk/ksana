import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: root

    property Window targetWindow
    property string title: "Ksana"
    property string subtitle: ""
    readonly property bool maximized: targetWindow ? windowChrome.isMaximized(targetWindow) : false

    signal systemMenuRequested(point globalPosition)

    height: 46
    color: "#101012"
    border.color: "#2c2b32"
    border.width: 0

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onDoubleClicked: {
            if (!targetWindow) {
                return
            }
            if (targetWindow.visibility === Window.Maximized) {
                targetWindow.showNormal()
            } else {
                targetWindow.showMaximized()
            }
        }
        onPressed: function(mouse) {
            if (!targetWindow) {
                return
            }
            if (mouse.button === Qt.RightButton) {
                root.systemMenuRequested(root.mapToGlobal(Qt.point(mouse.x, mouse.y)))
                return
            }
            targetWindow.startSystemMove()
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 8
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            radius: 5
            color: "#d29a45"
            Image {
                anchors.centerIn: parent
                width: 14
                height: 14
                source: "qrc:/icons/shield.svg"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Text {
                text: root.title
                color: "#f3f0e8"
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
            }

            Text {
                text: root.subtitle
                color: "#a49faa"
                font.pixelSize: 11
                elide: Text.ElideMiddle
                visible: text.length > 0
                Layout.fillWidth: true
            }
        }

        IconButton {
            iconSource: "qrc:/icons/minus.svg"
            ToolTip.text: "Minimize"
            ToolTip.visible: hovered
            onClicked: root.targetWindow.showMinimized()
        }

        IconButton {
            iconSource: "qrc:/icons/x.svg"
            hoverColor: "#4a2929"
            pressColor: "#603030"
            ToolTip.text: "Close"
            ToolTip.visible: hovered
            onClicked: root.targetWindow.close()
        }
    }
}
