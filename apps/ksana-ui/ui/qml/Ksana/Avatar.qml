import QtQuick

Rectangle {
    id: root
    property string label: ""
    property string symbol: ""
    property int size: 36
    property alias source: photo.source
    readonly property bool hasPhoto: photo.status === Image.Ready
    implicitWidth: size
    implicitHeight: size
    radius: 8
    color: Theme.selected
    Image {
        id: photo
        anchors.fill: parent
        visible: root.hasPhoto
        asynchronous: true
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        fillMode: Image.PreserveAspectCrop
        clip: true
    }
    Glyph { anchors.centerIn: parent; visible: !root.hasPhoto && !!root.symbol; name: root.symbol; size: 19; color: Theme.accent }
    UiText {
        anchors.centerIn: parent
        visible: !root.hasPhoto && !root.symbol
        text: root.label.slice(0, 4).toUpperCase()
        color: Theme.accent
        font.pixelSize: root.label.length > 2 ? 11 : 14
        font.weight: Font.DemiBold
    }
}
