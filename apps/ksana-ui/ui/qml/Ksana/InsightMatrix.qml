pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: matrix
    required property var rows
    required property string title
    property int page: 0
    readonly property int pages: Math.ceil(rows.length / 10)
    readonly property var slice: rows.slice(page * 10, page * 10 + 10)
    readonly property int peak: slice.reduce((v, r) => Math.max(v, ...r.hours), 1)
    property string hint: ""
    property bool numbers: false
    spacing: 7
    Layout.fillWidth: true
    onRowsChanged: { page = 0; hint = "" }
    RowLayout {
        Layout.fillWidth: true
        UiText { text: matrix.title; font.weight: Font.DemiBold; font.pixelSize: 14 }
        UiText { text: matrix.hint; Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; color: Theme.secondary }
        UiText { text: "少"; color: Theme.muted; font.pixelSize: 12 }
        Repeater {
            model: [Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4]
            delegate: Rectangle { required property color modelData; color: modelData; implicitWidth: 11; implicitHeight: 11; radius: 2 }
        }
        UiText { text: "多"; color: Theme.muted; font.pixelSize: 12 }
        AbstractButton {
            id: toggle
            implicitWidth: 48; implicitHeight: 26; hoverEnabled: true
            text: matrix.numbers ? "颜色" : "数值"
            onClicked: matrix.numbers = !matrix.numbers
            background: Rectangle { radius: 4; color: toggle.hovered || toggle.visualFocus ? Theme.hover : Theme.field }
            contentItem: UiText { text: toggle.text; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 12 }
        }
        RowLayout {
            visible: matrix.pages > 1
            IconButton { glyph: "next"; rotation: 180; hint: "上一页"; enabled: matrix.page > 0; onClicked: --matrix.page }
            UiText { text: (matrix.page + 1) + " / " + matrix.pages }
            IconButton { glyph: "next"; hint: "下一页"; enabled: matrix.page + 1 < matrix.pages; onClicked: ++matrix.page }
        }
    }
    Repeater {
        model: matrix.slice.length + 1
        delegate: RowLayout {
            id: row
            required property int index
            readonly property var dataRow: matrix.slice[index - 1]
            Layout.fillWidth: true
            spacing: 3
            UiText { Layout.preferredWidth: 106; text: row.dataRow?.label ?? ""; font.pixelSize: 12 }
            Repeater {
                model: 24
                delegate: Rectangle {
                    id: cell
                    required property int index
                    readonly property int count: row.dataRow?.hours[index] ?? 0
                    readonly property int level: count ? Math.min(4, 1 + Math.floor(4 * Math.log1p(count) / Math.log1p(matrix.peak))) : 0
                    readonly property string description: (row.dataRow?.label ?? "") + "   " + index + ":00–" + index + ":59    " + count + " 条"
                    Layout.fillWidth: true; Layout.preferredWidth: 1; implicitHeight: 23; radius: 3
                    color: !row.index ? "transparent" : matrix.numbers ? Theme.field : [Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4][level]
                    border.width: hover.hovered ? 1 : 0; border.color: Theme.ink
                    Accessible.name: row.index ? description : String(index)
                    UiText {
                        visible: !row.index || matrix.numbers
                        anchors.fill: parent; horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: 11; minimumPixelSize: 8; fontSizeMode: Text.HorizontalFit
                        text: row.index ? cell.count : cell.index; color: row.index && cell.count ? Theme.ink : Theme.muted
                    }
                    HoverHandler { id: hover; enabled: row.index > 0; onHoveredChanged: matrix.hint = hovered ? cell.description : "" }
                }
            }
        }
    }
}
