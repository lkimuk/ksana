pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: regions
    required property var stats
    required property bool group
    required property bool compact
    readonly property var rows: stats.regions ?? []
    readonly property var counts: stats.provinces ?? ({})
    readonly property int peak: Math.max(1, ...Object.values(counts))
    readonly property var tiles: [
        [9,0,"黑龙江"], [8,1,"内蒙古"], [9,1,"吉林"], [0,2,"新疆"], [4,2,"甘肃"], [6,2,"河北"], [7,2,"北京"], [8,2,"天津"], [9,2,"辽宁"],
        [2,3,"青海"], [4,3,"宁夏"], [5,3,"陕西"], [6,3,"山西"], [7,3,"山东"], [0,4,"西藏"], [3,4,"四川"], [5,4,"重庆"], [6,4,"河南"], [7,4,"安徽"], [8,4,"江苏"],
        [4,5,"贵州"], [5,5,"湖南"], [6,5,"湖北"], [7,5,"江西"], [8,5,"浙江"], [9,5,"上海"], [3,6,"云南"], [4,6,"广西"], [6,6,"广东"], [8,6,"福建"],
        [5,7,"海南"], [6,7,"澳门"], [7,7,"香港"], [9,7,"台湾"]]
    spacing: compact ? 6 : 12
    RowLayout {
        UiText { text: regions.group ? "群成员地域分布" : "联系人地域分布"; font.pixelSize: 14; font.weight: Font.DemiBold; Layout.fillWidth: true }
        UiText { text: (regions.group ? "本地群名册" : "区间内的个人会话") + "   ·   未填写地区 " + (regions.stats.noRegion ?? 0) + " 人"; font.pixelSize: 12; color: Theme.muted }
    }
    UiText {
        visible: !regions.rows.length; color: Theme.secondary
        text: regions.group && !regions.stats.listed ? "没有可用的本地群名册，无法统计地域。" : "没有可用的地区资料。"
    }
    RowLayout {
        visible: regions.rows.length > 0
        Layout.fillWidth: true; spacing: 26
        ColumnLayout {
            Layout.fillWidth: true; Layout.preferredWidth: 550; spacing: 8
            UiText { text: "省级方格图 · 人数"; font.pixelSize: 12; color: Theme.muted }
            Item {
                id: map
                Layout.fillWidth: true; implicitHeight: unit * 8
                objectName: "regionTiles"
                readonly property real unit: Math.min(regions.compact ? 42 : 54, Math.floor(width / 10))
                Repeater {
                    model: regions.tiles
                    delegate: Rectangle {
                        id: tile
                        required property var modelData
                        readonly property int count: regions.counts[modelData[2]] ?? 0
                        x: Math.floor((map.width - 10 * map.unit) / 2) + map.unit * modelData[0]; y: map.unit * modelData[1]
                        width: map.unit - 3; height: width; radius: 5
                        color: count ? Qt.alpha(Theme.chartMe, 0.12 + 0.36 * count / regions.peak) : Theme.field
                        border.width: count ? 1 : 0; border.color: Theme.chartMe
                        Column {
                            anchors.centerIn: parent
                            UiText { text: tile.modelData[2]; anchors.horizontalCenter: parent.horizontalCenter; font.pixelSize: 11; color: tile.count ? Theme.ink : Theme.muted }
                            UiText { visible: tile.count > 0; text: tile.count; anchors.horizontalCenter: parent.horizontalCenter; font.pixelSize: 12; font.weight: Font.DemiBold }
                        }
                    }
                }
            }
        }
        ColumnLayout {
            Layout.preferredWidth: 320; Layout.maximumWidth: 338; Layout.minimumWidth: 286; Layout.alignment: Qt.AlignTop; spacing: 8
            UiText { text: "地区明细 · 人数"; font.pixelSize: 12; color: Theme.muted }
            ListView {
                Layout.fillWidth: true; Layout.preferredHeight: map.height; clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                model: regions.rows
                delegate: RowLayout {
                    id: entry
                    required property var modelData
                    width: ListView.view.width - 14; height: 33
                    UiText { text: entry.modelData.label; Layout.preferredWidth: 146 }
                    Item {
                        Layout.fillWidth: true; implicitHeight: 7
                        Rectangle { color: Theme.chartMe; radius: 2; height: parent.height; width: parent.width * entry.modelData.total / (regions.rows[0]?.total ?? 1) }
                    }
                    UiText { text: entry.modelData.total; Layout.preferredWidth: 44; horizontalAlignment: Text.AlignRight }
                }
            }
        }
    }
    UiText { visible: regions.rows.length > 0; text: "仅使用本地资料中的地区字段，不代表实时位置。方格图按省级名称匹配，其他地区见明细。"; font.pixelSize: 12; color: Theme.muted }
}
