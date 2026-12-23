pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: plot
    required property var points
    required property string title
    property string mode: "line" // line, area, bars, hours, share or duration
    property string peerLabel: "对方"
    property string totalLabel: "合计"
    property int plotHeight: 172
    property bool table: false
    property bool totalsOnly: false
    readonly property int n: points.length
    readonly property bool bars: mode === "hours" || mode === "share" || mode === "bars"
    readonly property real ceiling: {
        if (mode === "share") return 100
        let peak = 1
        for (const p of points) peak = Math.max(peak, totalsOnly ? p.total : Math.max(p.me, p.peer))
        const magnitude = Math.pow(10, Math.floor(Math.log10(peak)))
        const step = Math.max(1, magnitude / 10)
        return peak < 4 ? Math.ceil(peak) : 4 * Math.ceil(peak / (4 * step)) * step
    }
    function value(v) {
        if (v < 0) return "—"
        if (mode !== "duration") return String(v)
        return v < 60 ? v + "秒" : v < 3600 ? +(v / 60).toFixed(1) + "分" : +(v / 3600).toFixed(1) + "时"
    }
    function description(p, mine) {
        const v = totalsOnly ? p.total : mine ? p.me : p.peer
        if (mode !== "share") return value(v)
        return p.me + p.peer ? v + " 次 · " + (100 * v / (p.me + p.peer)).toFixed(1) + "%" : "—"
    }
    spacing: 6
    RowLayout {
        Layout.fillWidth: true
        spacing: 14
        UiText { text: plot.title; font.weight: Font.DemiBold; font.pixelSize: 14; Layout.fillWidth: true }
        Row {
            spacing: 6
            Rectangle { width: 9; height: 9; radius: 5; color: Theme.chartMe; anchors.verticalCenter: parent.verticalCenter }
            UiText { text: plot.totalsOnly ? plot.totalLabel : "我"; font.pixelSize: 12; color: Theme.secondary }
        }
        Row {
            visible: !plot.totalsOnly
            spacing: 6
            Rectangle { width: 9; height: 9; radius: 1; color: Theme.chartPeer; anchors.verticalCenter: parent.verticalCenter }
            UiText { text: plot.peerLabel; font.pixelSize: 12; color: Theme.secondary }
        }
        AbstractButton {
            id: toggle
            implicitHeight: 26
            implicitWidth: 44
            hoverEnabled: true
            text: plot.table ? "图表" : "表格"
            onClicked: plot.table = !plot.table
            background: Rectangle { radius: 4; color: toggle.hovered || toggle.visualFocus ? Theme.hover : Theme.field }
            contentItem: UiText { text: toggle.text; color: Theme.secondary; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter }
        }
    }
    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: plot.plotHeight
        visible: !plot.table
        id: graphArea
        readonly property int ticks: Math.min(4, Math.max(1, Math.floor(plot.ceiling)))
        Repeater {
            model: graphArea.ticks + 1
            delegate: UiText {
                required property int index
                readonly property real raw: plot.ceiling * (1 - index / graphArea.ticks)
                width: chart.x - 8
                y: chart.y + 4 + (chart.height - 8) * index / graphArea.ticks - height / 2
                horizontalAlignment: Text.AlignRight
                text: plot.mode === "share" ? raw + "%" : plot.value(+raw.toFixed(1))
                color: Theme.muted
                font.pixelSize: 11
            }
        }
        Canvas {
            id: chart
            x: plot.mode === "duration" ? 54 : 48
            y: 9
            width: parent.width - x - 12
            height: parent.height - 34
            property color me: Theme.chartMe
            property color peer: Theme.chartPeer
            property color grid: Theme.line
            property var samples: plot.points
            property string kind: plot.mode
            property bool single: plot.totalsOnly
            onSingleChanged: requestPaint()
            onSamplesChanged: requestPaint()
            onKindChanged: requestPaint()
            onGridChanged: requestPaint()
            onVisibleChanged: if (visible) requestPaint()
            function xpos(i) {
                if (plot.bars) return (i + 0.5) * width / plot.n
                return plot.n < 2 ? width / 2 : 4 + (width - 8) * i / (plot.n - 1)
            }
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const n = plot.n
                if (!n || width < 10) return
                const h = height - 8
                ctx.strokeStyle = grid
                ctx.lineWidth = 1
                for (let j = 0; j <= graphArea.ticks; j++) {
                    const y = 4.5 + Math.round(h * j / graphArea.ticks)
                    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(width, y); ctx.stroke()
                }
                if (plot.bars) {
                    const w = Math.min(width / n * 0.72, 32)
                    for (let i = 0; i < n; i++) {
                        const p = samples[i], sum = p.me + p.peer, x = xpos(i) - w / 2
                        if (single) {
                            const bar = h * p.total / plot.ceiling
                            ctx.fillStyle = me
                            ctx.fillRect(x, 4 + h - bar, w, bar)
                            continue
                        }
                        if (!sum) continue
                        const stacked = plot.mode === "share"
                        const a = h * p.me / (stacked ? sum : plot.ceiling)
                        const b = h * p.peer / (stacked ? sum : plot.ceiling)
                        ctx.fillStyle = me
                        ctx.fillRect(x, 4 + h - a, stacked ? w : w * 0.45, a)
                        ctx.fillStyle = peer
                        ctx.fillRect(stacked ? x : x + w * 0.55, stacked ? 4 : 4 + h - b, stacked ? w : w * 0.45, b)
                    }
                    return
                }
                for (let side = 0; side < (single ? 1 : 2); side++) {
                    const key = single ? "total" : side ? "peer" : "me"
                    ctx.fillStyle = ctx.strokeStyle = side ? peer : me
                    ctx.lineWidth = 2
                    ctx.lineJoin = "round"
                    ctx.beginPath()
                    let gap = true
                    for (let i = 0; i < n; i++) {
                        const v = samples[i][key]
                        if (v < 0) { gap = true; continue }
                        const x = xpos(i), y = 4 + h * (1 - v / plot.ceiling)
                        if (gap) ctx.moveTo(x, y); else ctx.lineTo(x, y)
                        if (n < 36 || (gap && (i === n - 1 || samples[i+1][key] < 0))) {
                            if (side) ctx.fillRect(x - 2.5, y - 2.5, 5, 5)
                            else { ctx.moveTo(x+3, y); ctx.arc(x, y, 2, 0, 2*Math.PI); ctx.moveTo(x, y) }
                        }
                        gap = false
                    }
                    ctx.stroke()
                    if (plot.mode === "area" && n > 1) {
                        ctx.lineTo(xpos(n - 1), 4 + h); ctx.lineTo(xpos(0), 4 + h); ctx.closePath()
                        ctx.globalAlpha = 0.18; ctx.fill(); ctx.globalAlpha = 1
                    }
                }
            }
            HoverHandler { id: hover }
            readonly property int selected: {
                if (!hover.hovered || !plot.n) return -1
                const ratio = hover.point.position.x / width
                return Math.min(plot.n - 1, Math.max(0, plot.bars ? Math.floor(ratio * plot.n) : Math.round(ratio * (plot.n - 1))))
            }
            Rectangle {
                visible: chart.selected >= 0
                x: visible ? chart.xpos(chart.selected) : 0
                width: 1; height: parent.height; color: Theme.muted
            }
            Rectangle {
                id: tooltip
                readonly property var point: chart.selected >= 0 ? plot.points[chart.selected] : null
                visible: !!point
                color: Theme.field; radius: 5; border.color: Theme.edge
                width: tip.implicitWidth + 22; height: tip.implicitHeight + 16
                x: hover.point.position.x > parent.width / 2 ? hover.point.position.x - width - 12 : hover.point.position.x + 12
                y: 3
                Column {
                    id: tip
                    anchors.centerIn: parent
                    spacing: 3
                    UiText { text: tooltip.point?.label ?? ""; font.weight: Font.DemiBold }
                    UiText { text: tooltip.point ? (plot.totalsOnly ? plot.totalLabel + "    " : "我    ") + plot.description(tooltip.point, true) : ""; font.pixelSize: 12 }
                    UiText { visible: !plot.totalsOnly; text: tooltip.point ? plot.peerLabel + "    " + plot.description(tooltip.point, false) : ""; font.pixelSize: 12 }
                }
            }
        }
        Repeater {
            model: plot.mode === "hours" ? 8 : Math.min(plot.n, Math.max(2, Math.floor(chart.width / 84)))
            delegate: UiText {
                required property int index
                readonly property int pointIndex: plot.mode === "hours" ? index * 3 : labels.count < 2 ? 0 : Math.round(index * (plot.n - 1) / (labels.count - 1))
                text: plot.points[pointIndex]?.label ?? ""
                x: Math.min(graphArea.width - width, Math.max(0, chart.x + chart.xpos(pointIndex) - width / 2))
                anchors.bottom: graphArea.bottom
                font.pixelSize: 11; color: Theme.muted
            }
            id: labels
        }
    }
    ListView {
        Layout.fillWidth: true
        Layout.preferredHeight: plot.plotHeight
        visible: plot.table
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: visible ? plot.points : []
        ScrollBar.vertical: ScrollBar {}
        delegate: RowLayout {
            id: tableRow
            required property var modelData
            width: ListView.view.width - 14; height: 30
            UiText { text: tableRow.modelData.label; Layout.preferredWidth: 130; color: Theme.secondary }
            UiText { text: (plot.totalsOnly ? plot.totalLabel + "    " : "我    ") + plot.description(tableRow.modelData, true); Layout.fillWidth: true }
            UiText { visible: !plot.totalsOnly; text: plot.peerLabel + "    " + plot.description(tableRow.modelData, false); Layout.fillWidth: true }
        }
    }
}
