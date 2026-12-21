import QtQuick
import QtQuick.Controls.impl

Item {
    id: glyph
    property string name: ""
    property color color: Theme.secondary
    property int size: 17
    implicitWidth: size
    implicitHeight: size
    IconImage {
        anchors.fill: parent
        source: glyph.name ? "qrc:/icons/" + glyph.name + ".svg" : ""
        sourceSize: Qt.size(glyph.size * 2, glyph.size * 2)
        fillMode: Image.PreserveAspectFit
        color: glyph.color
        mipmap: true
    }
}
