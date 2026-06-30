import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: root

    property Window targetWindow
    readonly property bool maximized: targetWindow ? windowChrome.isMaximized(targetWindow) : false

    signal systemMenuRequested(point globalPosition)

    implicitHeight: 40
    color: "#444341"

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: "#444341"
        z: 2
    }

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

    Row {
        id: windowButtons

        anchors.top: parent.top
        anchors.right: parent.right
        width: 144
        height: parent.height
        spacing: 0

        WindowControlButton {
            height: parent.height
            buttonType: "minimize"
            description: "Minimize"
            onClicked: {
                if (root.targetWindow) {
                    root.targetWindow.showMinimized()
                }
            }
        }

        WindowControlButton {
            height: parent.height
            buttonType: root.maximized ? "restore" : "maximize"
            description: root.maximized ? "Restore" : "Maximize"
            onClicked: {
                if (!root.targetWindow) {
                    return
                }
                if (root.targetWindow.visibility === Window.Maximized) {
                    root.targetWindow.showNormal()
                } else {
                    root.targetWindow.showMaximized()
                }
            }
        }

        WindowControlButton {
            height: parent.height
            buttonType: "close"
            description: "Close"
            onClicked: {
                if (root.targetWindow) {
                    root.targetWindow.close()
                }
            }
        }
    }

    component WindowControlButton: ToolButton {
        id: control

        property string buttonType: "minimize"
        property string description: ""
        readonly property string iconGlyph: {
            if (buttonType === "minimize") {
                return "\uE921"
            }
            if (buttonType === "maximize") {
                return "\uE922"
            }
            if (buttonType === "restore") {
                return "\uE923"
            }
            return "\uE8BB"
        }
        readonly property bool closeButton: buttonType === "close"

        implicitWidth: 48
        implicitHeight: 40
        padding: 0
        hoverEnabled: true
        ToolTip.text: description
        ToolTip.visible: hovered

        background: Rectangle {
            radius: 0
            color: control.down
                   ? (control.closeButton ? "#a82215" : "#55524e")
                   : control.hovered
                     ? (control.closeButton ? "#c42b1c" : "#504e4b")
                     : "transparent"
        }

        contentItem: Text {
            text: control.iconGlyph
            color: control.closeButton && control.hovered ? "#ffffff" : "#f3f0e8"
            font.family: "Segoe MDL2 Assets"
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            renderType: Text.NativeRendering
        }
    }
}
