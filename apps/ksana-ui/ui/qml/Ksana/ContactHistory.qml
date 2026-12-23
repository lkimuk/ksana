pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: history
    required property var stats
    signal inspect(string id, int year)
    readonly property var years: stats.rankings ?? []
    readonly property var flows: stats.flows ?? []
    property int offset: Math.max(0, years.length - 4)
    property int pair: flows.length - 1
    onPairChanged: selectedLink = -1
    readonly property var visibleYears: years.slice(offset, offset + 4)
    readonly property var links: flows[pair]?.links ?? []
    property string focusId: ""
    property int selectedLink: -1
    readonly property var tiers: ["前 5 名", "第 6–20 名", "第 21 名及以后", "当年无记录"]
    onYearsChanged: { offset = Math.max(0, years.length - 4); focusId = "" }
    onFlowsChanged: { pair = flows.length - 1; selectedLink = -1 }
    spacing: 9
    component Hint: UiText { color: Theme.muted; font.pixelSize: 12 }
    component Title: UiText { font.pixelSize: 14; font.weight: Font.DemiBold }
    RowLayout {
        Title { text: "年度联系人前五名" }
        Hint { text: "按消息数排序 · 连线表示相邻两年均在榜，点击查看当年分析"; Layout.fillWidth: true }
        IconButton { visible: history.years.length > 4; glyph: "next"; rotation: 180; hint: "早一年"; enabled: history.offset > 0; onClicked: --history.offset }
        IconButton { visible: history.years.length > 4; glyph: "next"; hint: "晚一年"; enabled: history.offset + 4 < history.years.length; onClicked: ++history.offset }
    }
    Item {
        id: chart
        Layout.fillWidth: true; implicitHeight: 225
        readonly property real stride: (width - 32 - box) / Math.max(1, history.visibleYears.length - 1)
        readonly property real box: Math.min(184, width / 5.4)
        Canvas {
            anchors.fill: parent
            property var years: history.visibleYears
            property string highlight: history.focusId
            property color ink: Theme.chartMe
            onHighlightChanged: requestPaint()
            onYearsChanged: requestPaint()
            onInkChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d"); ctx.reset(); ctx.strokeStyle = ink
                for (let i = 1; i < years.length; ++i) {
                    const a = years[i-1].top, b = years[i].top
                    for (let j = 0; j < a.length; ++j) {
                        const k = b.findIndex(p => p.id === a[j].id)
                        if (k < 0) continue
                        const left = 32 + (i-1)*chart.stride + chart.box, right = 32 + i*chart.stride, mid = (left+right)/2
                        ctx.globalAlpha = !highlight ? 0.72 : a[j].id === highlight ? 1 : 0.15
                        ctx.lineWidth = a[j].id === highlight ? 3 : 1.6
                        ctx.beginPath(); ctx.moveTo(left, 43 + j*40)
                        ctx.bezierCurveTo(mid, 43+j*40, mid, 43+k*40, right, 43+k*40); ctx.stroke()
                    }
                }
            }
        }
        Repeater {
            model: 5
            delegate: Hint { required property int index; y: 27 + index*40; height: 32; text: index + 1 }
        }
        Repeater {
            model: history.visibleYears
            delegate: Item {
                id: year
                required property int index
                required property var modelData
                x: 32 + index * chart.stride; width: history.visibleYears.length === 1 ? chart.width - 32 : chart.box; height: chart.height
                Hint { text: year.modelData.year + " 年"; width: parent.width; horizontalAlignment: Text.AlignHCenter }
                Repeater {
                    model: year.modelData.top
                    delegate: AbstractButton {
                        id: contact
                        required property int index
                        required property var modelData
                        y: 27 + index*40; height: 32; width: year.width; padding: 8; hoverEnabled: true
                        text: modelData.label
                        objectName: "annualContact" + year.index + "_" + index
                        onHoveredChanged: history.focusId = hovered ? modelData.id : ""
                        onClicked: history.inspect(modelData.id, year.modelData.year)
                        background: Rectangle {
                            radius: 5; color: contact.modelData.id === history.focusId ? Theme.selected : Theme.field
                            border.width: contact.visualFocus || contact.modelData.id === history.focusId ? 1 : 0; border.color: Theme.chartMe
                        }
                        contentItem: RowLayout {
                            UiText { text: contact.text; Layout.fillWidth: true; font.pixelSize: 12 }
                            Hint { text: contact.modelData.total; color: Theme.secondary }
                        }
                    }
                }
                Hint { visible: !year.modelData.top.length; y: 35; text: "无记录"; anchors.horizontalCenter: parent.horizontalCenter }
            }
        }
    }
    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
    RowLayout {
        Title { text: "联系人排名流向" }
        Hint { Layout.fillWidth: true; text: "带宽表示人数 · 按两年内出现过的联系人去重" }
        IconButton { visible: history.flows.length > 1; glyph: "next"; rotation: 180; hint: "上一组"; enabled: history.pair > 0; onClicked: --history.pair }
        UiText { visible: history.pair >= 0; readonly property int year: history.flows[history.pair]?.year ?? 0; text: (year - 1) + " 年  →  " + year + " 年" }
        IconButton { visible: history.flows.length > 1; glyph: "next"; hint: "下一组"; enabled: history.pair + 1 < history.flows.length; onClicked: ++history.pair }
    }
    Hint { visible: !history.links.length; text: history.years.length < 2 ? "选择跨年的时间范围即可查看流向。" : "这两年没有个人会话记录。" }
    Item {
        id: flow
        visible: history.links.length > 0
        Layout.fillWidth: true; implicitHeight: 169
        readonly property int total: history.links.reduce((n, v) => n + v.total, 0)
        readonly property real unit: (height - 36) / Math.max(1, total)
        function sum(side, index) { return history.links.reduce((n, v) => n + (v[side] === index ? v.total : 0), 0) }
        function start(side, index) { return index * 12 + history.links.reduce((n, v) => n + (v[side] < index ? v.total : 0), 0) * unit }
        Canvas {
            anchors.fill: parent; anchors.leftMargin: 150; anchors.rightMargin: 150
            property var links: history.links
            property color ink: Theme.chartMe
            property int selected: history.selectedLink
            onLinksChanged: requestPaint()
            onInkChanged: requestPaint()
            onSelectedChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d"); ctx.reset(); ctx.fillStyle = ink
                const left = [0,0,0,0], right = [0,0,0,0], mid = width / 2
                for (let i = 0; i < links.length; ++i) {
                    const l = links[i], h = l.total * flow.unit
                    const a = flow.start("from",l.from) + left[l.from], b = flow.start("to",l.to) + right[l.to]
                    left[l.from] += h; right[l.to] += h
                    ctx.globalAlpha = selected < 0 ? 0.46 : selected === i ? 0.95 : 0.12
                    ctx.beginPath(); ctx.moveTo(0,a); ctx.bezierCurveTo(mid,a,mid,b,width,b); ctx.lineTo(width,b+h)
                    ctx.bezierCurveTo(mid,b+h,mid,a+h,0,a+h); ctx.closePath(); ctx.fill()
                }
            }
        }
        Repeater {
            model: 8
            delegate: Item {
                id: node
                required property int index
                readonly property string side: index < 4 ? "from" : "to"
                readonly property int count: flow.sum(side, index % 4)
                visible: count > 0; x: index < 4 ? 0 : parent.width - width; width: 150
                y: flow.start(side, index % 4); height: flow.unit * count
                Rectangle { width: 5; x: node.index < 4 ? 145 : 0; height: parent.height; color: Theme.chartMe }
                Hint {
                    anchors.verticalCenter: parent.verticalCenter; width: 135; x: node.index < 4 ? 0 : 15; font.pixelSize: 11
                    horizontalAlignment: node.index < 4 ? Text.AlignRight : Text.AlignLeft
                    text: history.tiers[node.index%4] + "  " + node.count + " 人"; color: Theme.secondary
                }
            }
        }
    }
    GridLayout {
        Layout.fillWidth: true; columns: 2; columnSpacing: 18; rowSpacing: 2
        Repeater {
            model: history.links
            delegate: Rectangle {
                id: link
                required property int index
                required property var modelData
                Layout.fillWidth: true; Layout.preferredWidth: 1; implicitHeight: 26; radius: 4
                color: hover.hovered ? Theme.hover : "transparent"
                HoverHandler { id: hover; onHoveredChanged: history.selectedLink = hovered ? link.index : -1 }
                Hint { x: 6; anchors.verticalCenter: parent.verticalCenter; text: history.tiers[link.modelData.from] + "   →   " + history.tiers[link.modelData.to] }
                UiText { anchors.right: parent.right; anchors.rightMargin: 6; anchors.verticalCenter: parent.verticalCenter; text: link.modelData.total + " 人" }
            }
        }
    }
}
