pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: ranks
    required property var rows
    required property int total
    property bool members: false
    property bool oldest: false
    signal chosen(var entry)
    property int page: 0
    readonly property int pages: Math.ceil(rows.length / 20)
    readonly property var slice: rows.slice(page * 20, page * 20 + 20)
    spacing: 2
    Layout.fillWidth: true
    onRowsChanged: page = 0
    component Head: UiText { color: Theme.muted; font.pixelSize: 12; horizontalAlignment: Text.AlignRight }
    RowLayout {
        Layout.fillWidth: true; Layout.rightMargin: 26; Layout.leftMargin: 4; spacing: 12
        Head { text: ranks.members ? "发言成员" : "会话"; Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft }
        Head { text: "消息数"; Layout.preferredWidth: 74 }
        Head { text: ranks.oldest ? "间隔天数" : "占比"; Layout.preferredWidth: 70 }
        Head { text: "活跃天数"; Layout.preferredWidth: 72 }
        Head { text: ranks.members ? "最近发言" : "最近消息"; Layout.preferredWidth: 105 }
    }
    Repeater {
        model: ranks.slice
        delegate: AbstractButton {
            id: row
            required property int index
            required property var modelData
            objectName: "insightRow" + index
            Layout.fillWidth: true; implicitHeight: 40; padding: 4; hoverEnabled: true
            text: modelData.label
            ToolTip.text: text
            ToolTip.visible: hovered && name.truncated
            ToolTip.delay: 300
            background: Rectangle { color: row.hovered || row.visualFocus ? Theme.hover : "transparent"; radius: 5 }
            onClicked: ranks.chosen(modelData)
            contentItem: RowLayout {
                spacing: 12
                Head { text: row.index + 1 + ranks.page * 20; Layout.preferredWidth: 26; horizontalAlignment: Text.AlignLeft }
                Avatar { visible: !ranks.members; size: 26; label: row.text.slice(0, 1); source: row.modelData.avatar ?? "" }
                UiText { id: name; text: row.text; Layout.preferredWidth: 155; Layout.fillWidth: ranks.oldest }
                Item {
                    visible: !ranks.oldest; Layout.fillWidth: true; implicitHeight: 9
                    Rectangle {
                        color: Theme.chartMe; height: parent.height; radius: 2
                        width: parent.width * row.modelData.total / Math.max(1, ranks.rows[0]?.total ?? 1)
                    }
                }
                UiText { text: row.modelData.total; horizontalAlignment: Text.AlignRight; Layout.preferredWidth: 74 }
                UiText {
                    readonly property real pct: 100 * row.modelData.total / Math.max(1, ranks.total)
                    text: ranks.oldest ? row.modelData.gap : pct < 0.1 ? "<0.1%" : pct.toFixed(1) + "%"
                    Layout.preferredWidth: 70; horizontalAlignment: Text.AlignRight
                }
                UiText { text: row.modelData.days; Layout.preferredWidth: 72; horizontalAlignment: Text.AlignRight }
                UiText { text: row.modelData.last; Layout.preferredWidth: 105; horizontalAlignment: Text.AlignRight; color: Theme.secondary }
                Glyph { name: "next"; size: 12; Layout.preferredWidth: 10 }
            }
        }
    }
    RowLayout {
        visible: ranks.pages > 1; Layout.alignment: Qt.AlignHCenter
        IconButton { glyph: "next"; rotation: 180; hint: "上一页"; enabled: ranks.page > 0; onClicked: --ranks.page }
        UiText { text: (ranks.page + 1) + " / " + ranks.pages }
        IconButton { glyph: "next"; hint: "下一页"; enabled: ranks.page + 1 < ranks.pages; onClicked: ++ranks.page }
    }
}
