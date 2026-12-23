pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: graph
    required property var edges
    signal chosen(var edge)
    readonly property var links: edges.slice(0, 10)
    property int selected: -1
    function names(key, label) {
        const result = []
        for (const e of links) if (!result.some(v => v.id === e[key])) result.push({id: e[key], label: e[label]})
        return result
    }
    readonly property var sources: names("from", "source")
    readonly property var targets: names("to", "target")
    function center(nodes, index) { return (index + 0.5) * diagram.height / Math.max(nodes.length, 1) }
    Layout.fillWidth: true; spacing: 8
    component Hint: UiText { color: Theme.muted; font.pixelSize: 12 }
    RowLayout {
        UiText { text: "发言人"; font.weight: Font.DemiBold }
        Hint { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: "互动最多的 " + graph.links.length + " 组关系 · 线越粗，互动消息越多" }
        UiText { text: "引用或 @ 的成员"; font.weight: Font.DemiBold }
    }
    Item {
        id: diagram
        Layout.fillWidth: true; implicitHeight: Math.max(126, 33 * Math.max(graph.sources.length, graph.targets.length))
        Canvas {
            anchors.fill: parent; anchors.leftMargin: 155; anchors.rightMargin: 155
            property var links: graph.links
            property int selected: graph.selected
            property color ink: Theme.chartMe
            onLinksChanged: requestPaint()
            onSelectedChanged: requestPaint()
            onInkChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d"); ctx.reset(); ctx.strokeStyle = ctx.fillStyle = ink
                for (let i = 0; i < links.length; ++i) {
                    const e = links[i], a = graph.center(graph.sources, graph.sources.findIndex(v => v.id === e.from))
                    const b = graph.center(graph.targets, graph.targets.findIndex(v => v.id === e.to))
                    ctx.globalAlpha = selected < 0 ? 0.6 : selected === i ? 1 : 0.15
                    ctx.lineWidth = 1 + 6 * e.total / links[0].total
                    ctx.beginPath(); ctx.moveTo(0,a); ctx.bezierCurveTo(width*0.48,a,width*0.52,b,width-10,b); ctx.stroke()
                    ctx.beginPath(); ctx.moveTo(width-11,b-6); ctx.lineTo(width-1,b); ctx.lineTo(width-11,b+6); ctx.closePath(); ctx.fill()
                }
            }
        }
        Repeater {
            model: [graph.sources, graph.targets]
            delegate: Item {
                id: col
                required property int index
                required property var modelData
                width: 155; height: parent.height; x: index ? parent.width - width : 0
                Repeater {
                    model: col.modelData
                    delegate: Rectangle {
                        id: node
                        required property int index
                        required property var modelData
                        y: graph.center(col.modelData, index) - 13; width: col.width; height: 26; radius: 5
                        color: graph.links[graph.selected]?.[col.index ? "to" : "from"] === modelData.id ? Theme.selected : Theme.field
                        UiText { anchors.fill: parent; anchors.margins: 4; horizontalAlignment: Text.AlignHCenter; text: node.modelData.label }
                    }
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true; Layout.rightMargin: 29; spacing: 14
        Hint { text: "互动明细 · 前 " + graph.edges.length + " 组"; Layout.fillWidth: true }
        Repeater {
            model: ["引用", "@ 提及", "合计"]
            delegate: Hint { required property string modelData; text: modelData; Layout.preferredWidth: 72; horizontalAlignment: Text.AlignRight }
        }
    }
    Repeater {
        model: graph.edges
        delegate: AbstractButton {
            id: row
            required property var modelData
            required property int index
            objectName: "interactionRow" + index
            Layout.fillWidth: true; implicitHeight: 30; padding: 3; hoverEnabled: true
            text: modelData.source + " → " + modelData.target
            onClicked: graph.chosen(modelData)
            onHoveredChanged: graph.selected = hovered && index < graph.links.length ? index : -1
            background: Rectangle { color: row.hovered || row.visualFocus ? Theme.hover : "transparent"; radius: 5 }
            contentItem: RowLayout {
                spacing: 14
                UiText { text: row.text; Layout.fillWidth: true }
                Repeater {
                    model: [row.modelData.quotes, row.modelData.mentions, row.modelData.total]
                    delegate: UiText { required property int modelData; text: modelData; Layout.preferredWidth: 72; horizontalAlignment: Text.AlignRight }
                }
                Glyph { name: "next"; size: 12 }
            }
        }
    }
}
