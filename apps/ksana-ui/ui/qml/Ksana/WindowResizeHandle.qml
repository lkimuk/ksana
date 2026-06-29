import QtQuick
import QtQuick.Window

MouseArea {
    id: root

    property Window targetWindow
    property int edges: 0
    property bool maximized: false

    acceptedButtons: Qt.LeftButton
    enabled: targetWindow && !maximized
    cursorShape: Qt.ArrowCursor

    onPressed: function(mouse) {
        if (mouse.button === Qt.LeftButton && targetWindow) {
            targetWindow.startSystemResize(edges)
        }
    }
}
