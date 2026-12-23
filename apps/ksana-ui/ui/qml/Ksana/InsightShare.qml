pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

RowLayout {
    id: share
    required property var labels
    required property var counts
    required property string title
    required property string unit
    property string note
    readonly property int sum: counts.reduce((a, b) => a + b, 0)
    readonly property var colors: [Theme.chartMe, Theme.chartPeer, Theme.muted]
    Layout.fillWidth: true
    spacing: 24
    Item {
        Layout.preferredWidth: 124; Layout.preferredHeight: 124
        Canvas {
            id: ring
            anchors.fill: parent
            property var values: share.counts
            property var ringColors: share.colors
            onValuesChanged: requestPaint()
            onRingColorsChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d"); ctx.reset()
                const sum = values.reduce((a, b) => a + b, 0)
                if (!sum) return
                let angle = -Math.PI / 2
                ctx.lineWidth = 13
                for (let i = 0; i < values.length; ++i) {
                    const length = values[i] * 2 * Math.PI / sum
                    if (!length) continue
                    const gap = values[i] === sum ? 0 : Math.min(length * 0.15, 0.022)
                    ctx.beginPath(); ctx.strokeStyle = ringColors[i]
                    ctx.arc(width / 2, height / 2, width / 2 - 9, angle + gap, angle + length - gap)
                    ctx.stroke(); angle += length
                }
            }
        }
        Column {
            anchors.centerIn: parent
            UiText { anchors.horizontalCenter: parent.horizontalCenter; text: share.sum; font.pixelSize: 19; font.weight: Font.DemiBold }
            UiText { anchors.horizontalCenter: parent.horizontalCenter; text: "共计（" + share.unit + "）"; color: Theme.muted; font.pixelSize: 11 }
        }
    }
    ColumnLayout {
        Layout.fillWidth: true; spacing: 7
        UiText { text: share.title; font.pixelSize: 14; font.weight: Font.DemiBold }
        Repeater {
            model: share.labels
            delegate: RowLayout {
                required property int index
                required property string modelData
                Layout.fillWidth: true; spacing: 9
                Rectangle { implicitWidth: 10; implicitHeight: 10; radius: parent.index ? 1 : 5; color: share.colors[parent.index] }
                UiText { text: parent.modelData; Layout.fillWidth: true }
                UiText { text: (share.counts[parent.index] ?? 0) + " " + share.unit }
                UiText {
                    Layout.preferredWidth: 78; horizontalAlignment: Text.AlignRight; color: Theme.secondary
                    text: share.sum ? (100 * (share.counts[parent.index] ?? 0) / share.sum).toFixed(1) + "%" : "—"
                }
            }
        }
        UiText { Layout.fillWidth: true; visible: !!text; text: share.note; font.pixelSize: 12; color: Theme.muted; wrapMode: Text.Wrap }
    }
}
