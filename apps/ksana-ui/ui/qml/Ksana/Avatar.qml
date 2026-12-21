import QtQuick

Rectangle {
    id: root
    property string label: ""
    property string symbol: ""
    property int size: 36
    implicitWidth: size
    implicitHeight: size
    radius: 8
    color: Theme.selected
    Glyph { anchors.centerIn: parent; visible: !!root.symbol; name: root.symbol; size: 19; color: Theme.accent }
    UiText {
        anchors.centerIn: parent
        visible: !root.symbol
        text: root.label.slice(0, 4).toUpperCase()
        color: Theme.accent
        font.pixelSize: root.label.length > 2 ? 11 : 14
        font.weight: Font.DemiBold
    }
}
