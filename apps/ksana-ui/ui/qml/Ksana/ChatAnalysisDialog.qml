import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: dialog
    objectName: "chatAnalysisDialog"
    required property var analysis
    readonly property var stats: analysis.stats
    readonly property bool incomplete: (stats.unknown ?? 0) > 0
    readonly property bool unidentified: incomplete && stats.unknown === stats.total
    readonly property bool compact: height < 690
    property int tab: 0
    property int period: 2
    property string detailTitle: ""
    readonly property var rangeList: [0, -3, -12].concat(Array.from(stats.years || []))
    readonly property var rangeLabels: rangeList.map(y => y === 0 ? "全部时间" : y === -3 ? "近三个月" : y === -12 ? "近一年" : y + " 年")
    parent: Overlay.overlay
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent.width - 44, 980)
    height: Math.min(parent.height - 44, 740)
    padding: 24
    topPadding: 16
    bottomPadding: 15
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    background: Rectangle { color: Theme.panel; border.color: Theme.edge; radius: 10 }
    Overlay.modal: Rectangle { color: "#99000000" }
    onClosed: {
        tab = 0
        period = 2
        detailTitle = ""
        analysis.clear()
    }
    onTabChanged: {
        if (tab === 3) analysis.loadKeywords()
        scroll.contentY = 0
    }
    Connections {
        target: dialog.analysis
        function onDismissed() { dialog.close() }
        function onStatsChanged() {
            scroll.contentY = 0
            if (dialog.tab === 3 && dialog.analysis.stats.total) dialog.analysis.loadKeywords()
        }
    }
    function pct(n, total) {
        if (!total) return "—"
        const value = n * 100 / total
        if (n > 0 && value < 0.1) return "<0.1%"
        if (n < total && value > 99.9) return ">99.9%"
        return value.toFixed(1) + "%"
    }
    function time(v) {
        if (v < 0) return "—"
        if (v < 60) return v + " 秒"
        return v < 3600 ? +(v / 60).toFixed(1) + " 分钟" : +(v / 3600).toFixed(1) + " 小时"
    }
    function back() {
        analysis.clearDetails()
        detailTitle = ""
    }
    component Caption: UiText { font.pixelSize: 12; color: Theme.muted }
    component Heading: UiText { font.pixelSize: 14; font.weight: Font.DemiBold }
    component Rule: Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
    component Switcher: Row {
        id: selector
        required property var options
        required property int selected
        signal picked(int value)
        spacing: 4
        Repeater {
            model: selector.options
            delegate: AbstractButton {
                id: choice
                required property string modelData
                required property int index
                readonly property bool chosen: index === selector.selected
                text: modelData
                objectName: "analysisChoice" + index
                implicitWidth: Math.max(44, contentItem.implicitWidth + 22)
                implicitHeight: 28
                hoverEnabled: true
                background: Rectangle {
                    radius: 5
                    color: choice.chosen ? Theme.selected : choice.hovered || choice.visualFocus ? Theme.hover : "transparent"
                }
                contentItem: UiText {
                    text: choice.text
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 12
                    color: choice.chosen ? Theme.ink : Theme.secondary
                }
                onClicked: selector.picked(index)
            }
        }
    }
    component SplitBar: Row {
        required property real mine
        required property real peer
        property real unknown: 0
        readonly property real sum: mine + peer + unknown
        readonly property int segments: Number(mine > 0) + Number(peer > 0) + Number(unknown > 0)
        readonly property real usable: width - Math.max(0, segments - 1) * spacing
        spacing: width > 6 ? 2 : 0
        height: 8
        Rectangle { width: parent.sum ? parent.usable * parent.mine / parent.sum : 0; height: parent.height; radius: 2; color: Theme.chartMe }
        Rectangle { width: parent.sum ? parent.usable * parent.peer / parent.sum : 0; height: parent.height; radius: 2; color: Theme.chartPeer }
        Rectangle { width: parent.sum ? parent.usable * parent.unknown / parent.sum : 0; height: parent.height; radius: 2; color: Theme.muted }
    }
    component Stat: Column {
        required property string label
        required property string value
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        spacing: 4
        Caption { text: parent.label }
        UiText { text: parent.value; font.pixelSize: 22; font.weight: Font.DemiBold }
    }
    component PairLabel: RowLayout {
        required property string leftText
        required property string rightText
        Layout.fillWidth: true
        spacing: 7
        Rectangle { implicitWidth: 9; implicitHeight: 9; radius: 5; color: Theme.chartMe }
        UiText { text: parent.leftText; Layout.fillWidth: true }
        UiText { text: parent.rightText }
        Rectangle { implicitWidth: 9; implicitHeight: 9; radius: 1; color: Theme.chartPeer }
    }
    component TypeRows: ColumnLayout {
        Layout.fillWidth: true
        spacing: 10
        RowLayout {
            Heading { text: "消息类型"; Layout.fillWidth: true }
            Caption { text: "我"; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
            Caption { text: "对方"; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
            Caption { visible: dialog.incomplete; text: "未知"; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
            Caption { text: "合计占比"; Layout.preferredWidth: 84; horizontalAlignment: Text.AlignRight }
        }
        Repeater {
            model: dialog.stats.types ?? []
            delegate: RowLayout {
                required property var modelData
                id: typeRow
                readonly property real share: modelData.total / dialog.stats.total
                Layout.fillWidth: true
                spacing: 5
                UiText { text: modelData.label; Layout.preferredWidth: 68 }
                Item {
                    Layout.fillWidth: true
                    implicitHeight: 10
                    SplitBar { width: parent.width * typeRow.share; mine: typeRow.modelData.me; peer: typeRow.modelData.peer; unknown: typeRow.modelData.unknown; height: 10 }
                }
                UiText { text: modelData.me; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { text: modelData.peer; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { visible: dialog.incomplete; text: modelData.unknown; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { text: dialog.pct(modelData.total, dialog.stats.total); Layout.preferredWidth: 84; horizontalAlignment: Text.AlignRight }
            }
        }
    }
    Component {
        id: overview
        ColumnLayout {
            spacing: dialog.compact ? 9 : 16
            RowLayout {
                Layout.fillWidth: true
                Stat { label: dialog.analysis.range ? "记录跨度" : "首条记录至今"; value: dialog.stats.span + " 天" }
                Stat { label: "消息总数"; value: String(dialog.stats.total) }
                Stat { label: "活跃天数"; value: dialog.stats.active + " 天" }
                Stat { label: "最长连续聊天"; value: dialog.stats.streak + " 天" }
            }
            ColumnLayout {
                spacing: 7
                visible: !dialog.unidentified
                PairLabel {
                    leftText: "我   " + dialog.stats.me + " 条   " + dialog.pct(dialog.stats.me, dialog.stats.total)
                    rightText: "对方   " + dialog.stats.peer + " 条   " + dialog.pct(dialog.stats.peer, dialog.stats.total)
                }
                SplitBar { Layout.fillWidth: true; mine: dialog.stats.me ?? 0; peer: dialog.stats.peer ?? 0; unknown: dialog.stats.unknown ?? 0 }
            }
            Rule {}
            ActivityPlot {
                Layout.fillWidth: true
                totalsOnly: dialog.incomplete
                readonly property bool byDay: (dialog.stats.monthly?.length ?? 0) < 3
                title: byDay ? "每日消息数" : "每月消息数"
                points: (byDay ? dialog.stats.daily : dialog.stats.monthly) ?? []
                plotHeight: dialog.compact ? 110 : 156
            }
            Rule {}
            ActivityPlot {
                Layout.fillWidth: true
                title: "24 小时分布 · 最活跃时段 " + dialog.stats.hottest + ":00–" + dialog.stats.hottest + ":59"
                points: dialog.stats.hours ?? []
                mode: "hours"
                totalsOnly: dialog.incomplete
                plotHeight: dialog.compact ? 106 : 158
            }
        }
    }
    Component {
        id: trends
        ColumnLayout {
            spacing: dialog.compact ? 8 : 14
            RowLayout {
                Switcher {
                    objectName: "trendGranularity"
                    options: ["按日", "按周", "按月", "按年"]
                    selected: dialog.period
                    onPicked: value => dialog.period = value
                }
                Item { Layout.fillWidth: true }
                Caption { text: dialog.period === 1 ? "每周从周一开始" : "消息数（条）" }
            }
            ActivityPlot {
                Layout.fillWidth: true
                title: "聊天频率"
                totalsOnly: dialog.incomplete
                points: dialog.stats[["daily", "weekly", "monthly", "yearly"][dialog.period]] ?? []
                plotHeight: dialog.compact ? 136 : 192
            }
            Rule {}
            RowLayout {
                Heading { text: "每周活跃时段"; Layout.fillWidth: true }
                Caption { text: grid.hoverText }
                Caption { text: "少" }
                Repeater {
                    model: [Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4]
                    delegate: Rectangle { implicitWidth: 11; implicitHeight: 11; radius: 2; color: modelData }
                }
                Caption { text: "多" }
            }
            Grid {
                id: grid
                property string hoverText: ""
                Layout.fillWidth: true
                columns: 25
                spacing: 3
                Repeater {
                    model: 200
                    delegate: Item {
                        required property int index
                        readonly property int row: Math.floor(index / 25) - 1
                        readonly property int hour: index % 25 - 1
                        readonly property bool header: row < 0 || hour < 0
                        readonly property int amount: header ? 0 : dialog.stats.matrix?.[row * 24 + hour] ?? 0
                        readonly property string weekday: row < 0 ? "" : "一二三四五六日"[row]
                        readonly property string description: "周" + weekday + "  " + hour + ":00–" + hour + ":59   " + amount + " 条"
                        width: Math.floor((grid.width - 72) / 25)
                        height: dialog.compact ? 16 : 22
                        Accessible.name: header ? "" : description
                        Rectangle {
                            anchors.fill: parent
                            visible: !parent.header
                            radius: 3
                            readonly property int level: parent.amount ? Math.min(4, 1 + Math.floor(4 * Math.log1p(parent.amount) / Math.log1p(dialog.stats.maxCell))) : 0
                            color: [Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4][level]
                            border.width: cellHover.hovered ? 1 : 0
                            border.color: Theme.ink
                        }
                        Caption {
                            anchors.centerIn: parent
                            visible: parent.header
                            text: parent.hour < 0 ? parent.weekday : parent.hour
                        }
                        HoverHandler {
                            id: cellHover
                            enabled: !parent.header
                            onHoveredChanged: grid.hoverText = hovered ? parent.description : ""
                        }
                    }
                }
            }
        }
    }
    Component {
        id: interaction
        ColumnLayout {
            id: habits
            spacing: 8
            readonly property int knownStarts: (dialog.stats.startMe ?? 0) + (dialog.stats.startPeer ?? 0)
            Caption { text: "超过 6 小时没有消息算新一轮。区间首条计作开场；连续发言按最后一条计算等待时间，跨轮不计回复。" }
            Caption {
                visible: dialog.incomplete && !dialog.unidentified
                text: "发起占比只统计发起人明确的轮次，回复只统计相邻两条都能确认发送方的记录。"
            }
            Caption { visible: !habits.knownStarts; text: "无法确认本区间的对话发起人。" }
            PairLabel {
                visible: habits.knownStarts > 0
                readonly property int total: habits.knownStarts
                leftText: "我发起   " + dialog.stats.startMe + " 次   " + dialog.pct(dialog.stats.startMe, total)
                rightText: "对方发起   " + dialog.stats.startPeer + " 次   " + dialog.pct(dialog.stats.startPeer, total)
            }
            Caption {
                visible: !dialog.incomplete
                text: "平均每轮   我 " + (dialog.stats.me / Math.max(1, habits.knownStarts)).toFixed(1) + " 条     对方 " + (dialog.stats.peer / Math.max(1, habits.knownStarts)).toFixed(1) + " 条"
            }
            ActivityPlot { visible: habits.knownStarts > 0; Layout.fillWidth: true; title: "每月发起对话占比"; points: dialog.stats.starts ?? []; mode: "share"; plotHeight: 116 }
            Rule {}
            Heading { text: "回复时间中位数" }
            PairLabel {
                leftText: "我   " + dialog.time(dialog.stats.medianMe) + "   ·   " + dialog.stats.replyMe + " 次回复"
                rightText: "对方   " + dialog.time(dialog.stats.medianPeer) + "   ·   " + dialog.stats.replyPeer + " 次回复"
            }
            Repeater {
                model: dialog.stats.bins ?? []
                delegate: RowLayout {
                    id: bin
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    UiText { text: bin.modelData.label; Layout.preferredWidth: 105 }
                    Repeater {
                        model: 2
                        delegate: RowLayout {
                            required property int index
                            id: replyRow
                            readonly property int amount: index ? bin.modelData.peer : bin.modelData.me
                            readonly property int total: index ? dialog.stats.replyPeer : dialog.stats.replyMe
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Rectangle {
                                Layout.fillWidth: true; implicitHeight: 9; radius: 2; color: Theme.field
                                Rectangle {
                                    height: parent.height; radius: 2
                                    width: replyRow.total ? parent.width * replyRow.amount / replyRow.total : 0
                                    color: replyRow.index ? Theme.chartPeer : Theme.chartMe
                                }
                            }
                            Caption { text: (index ? "对方  " : "我  ") + dialog.pct(parent.amount, parent.total); Layout.preferredWidth: 88; horizontalAlignment: Text.AlignRight }
                        }
                    }
                }
            }
            Rule {}
            ActivityPlot { Layout.fillWidth: true; title: "每月回复中位数"; points: dialog.stats.monthlyMedian ?? []; mode: "duration"; plotHeight: 122 }
            Caption { visible: dialog.stats.monthlyMedian?.some(p => p.me < 0 || p.peer < 0) ?? false; text: "空白表示当月没有符合条件的回复。" }
        }
    }
    Component {
        id: contentPage
        ColumnLayout {
            id: ranks
            property int mode: 0
            readonly property var items: [dialog.analysis.words, dialog.analysis.emoji, dialog.analysis.phrases,
                dialog.analysis.people, dialog.analysis.places][mode]
            readonly property var hints: ["文字和回复正文 · 按出现次数排序", "含可识别的微信内置表情",
                "出现至少两次的短句 · 忽略首尾标点", "按 @ 提及和常用称呼匹配，可能有遗漏或误判", "按常见地名和地址后缀匹配，可能有遗漏或误判"]
            spacing: 14
            TypeRows {}
            Rule {}
            RowLayout {
                Switcher {
                    options: ["高频词", "常用 Emoji", "口头禅", "人名候选", "地点候选"]
                    selected: ranks.mode
                    onPicked: value => ranks.mode = value
                }
                Item { Layout.fillWidth: true }
                Caption { text: ranks.hints[ranks.mode]; Layout.fillWidth: true; horizontalAlignment: Text.AlignRight }
            }
            Caption {
                visible: !ranks.items.length && !dialog.analysis.keywordError
                text: dialog.analysis.keywordsBusy ? "正在本地分析内容…" : "这段时间没有符合条件的记录"
            }
            RowLayout {
                visible: !!dialog.analysis.keywordError
                Caption { text: dialog.analysis.keywordError; color: Theme.warning }
                Button { text: "重试"; onClicked: dialog.analysis.loadKeywords() }
            }
            RowLayout {
                visible: !!ranks.items.length
                Caption { text: "前 " + ranks.items.length + " 名"; Layout.fillWidth: true }
                Caption { text: "我"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { text: "对方"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { visible: dialog.incomplete; text: "未知"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { text: "合计"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Item { implicitWidth: 24 }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Repeater {
                    model: ranks.items
                    delegate: AbstractButton {
                        id: word
                        required property var modelData
                        required property int index
                        objectName: "keyword" + index
                        Layout.fillWidth: true
                        implicitHeight: 34
                        hoverEnabled: true
                        text: modelData.label
                        background: Rectangle { radius: 4; color: word.hovered || word.visualFocus ? Theme.hover : "transparent" }
                        onClicked: {
                            dialog.detailTitle = word.text
                            dialog.analysis.showKeyword(word.modelData.lookup)
                        }
                        contentItem: RowLayout {
                            Caption { text: word.index + 1; Layout.preferredWidth: 32 }
                            UiText { text: word.text; Layout.preferredWidth: 128; font.pixelSize: ranks.mode === 1 ? 18 : 13 }
                            Item {
                                Layout.fillWidth: true
                                implicitHeight: 8
                                SplitBar {
                                    readonly property var first: ranks.items[0]
                                    width: first ? parent.width * sum / first.total : 0
                                    mine: word.modelData.me; peer: word.modelData.peer; unknown: word.modelData.unknown
                                }
                            }
                            UiText { text: word.modelData.me; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                            UiText { text: word.modelData.peer; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                            UiText { visible: dialog.incomplete; text: word.modelData.unknown; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                            UiText { text: word.modelData.total; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                            Glyph { name: "next"; size: 14; Layout.preferredWidth: 24 }
                        }
                    }
                }
            }
        }
    }
    Component {
        id: timeline
        ColumnLayout {
            spacing: 0
            Repeater {
                model: dialog.stats.events ?? []
                delegate: AbstractButton {
                    id: moment
                    required property var modelData
                    required property int index
                    objectName: "milestone" + index
                    text: modelData.title
                    Layout.fillWidth: true
                    implicitHeight: 55
                    hoverEnabled: true
                    background: Rectangle { radius: 4; color: moment.hovered || moment.visualFocus ? Theme.hover : "transparent" }
                    onClicked: {
                        dialog.detailTitle = moment.text
                        dialog.analysis.showMoment(modelData.position)
                    }
                    contentItem: RowLayout {
                        spacing: 14
                        Item {
                            Layout.preferredWidth: 32; Layout.fillHeight: true
                            Rectangle { width: 1; anchors.horizontalCenter: parent.horizontalCenter; height: parent.height; color: Theme.edge }
                            Rectangle { width: 11; height: 11; radius: 6; anchors.centerIn: parent; color: Theme.panel; border.color: Theme.chartMe; border.width: 2 }
                        }
                        Caption { text: moment.modelData.time; Layout.preferredWidth: 145 }
                        UiText { text: moment.text; Layout.fillWidth: true; font.pixelSize: 14 }
                        Glyph { name: "next"; size: 15; Layout.rightMargin: 12 }
                    }
                }
            }
        }
    }
    contentItem: ColumnLayout {
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Avatar { source: dialog.analysis.avatar; label: dialog.analysis.title.slice(0,1); size: 38 }
            ColumnLayout {
                spacing: 3
                Layout.fillWidth: true
                UiText { text: dialog.analysis.title; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.fillWidth: true }
                Caption { text: dialog.stats.total ? dialog.stats.from + " 至 " + dialog.stats.to : "聊天分析" }
            }
            ComboBox {
                id: rangeBox
                objectName: "analysisRange"
                visible: !dialog.detailTitle
                Layout.preferredWidth: 119
                Layout.preferredHeight: 32
                model: dialog.rangeLabels
                currentIndex: Math.max(0, dialog.rangeList.indexOf(dialog.analysis.range))
                onActivated: index => dialog.analysis.setRange(dialog.rangeList[index])
                background: Rectangle { radius: 5; color: Theme.field; border.color: rangeBox.visualFocus ? Theme.accent : Theme.line }
                indicator: Glyph { name: "expand"; size: 14; x: rangeBox.width - 23; y: 9 }
                contentItem: UiText { text: rangeBox.displayText; leftPadding: 4; font.pixelSize: 12 }
            }
            IconButton { glyph: "x"; hint: "关闭"; onClicked: dialog.close() }
        }
        RowLayout {
            visible: !dialog.detailTitle
            spacing: 20
            Repeater {
                model: ["概览", "聊天趋势", "互动习惯", "内容分析", "时光轴"]
                delegate: AbstractButton {
                    id: nav
                    required property int index
                    required property string modelData
                    objectName: "analysisTab" + index
                    implicitHeight: 34
                    implicitWidth: contentItem.implicitWidth + 12
                    text: modelData
                    hoverEnabled: true
                    onClicked: dialog.tab = index
                    contentItem: UiText {
                        text: nav.text
                        horizontalAlignment: Text.AlignHCenter
                        color: dialog.tab === nav.index || nav.hovered ? Theme.ink : Theme.secondary
                        font.weight: dialog.tab === nav.index ? Font.DemiBold : Font.Normal
                    }
                    background: Rectangle {
                        color: nav.visualFocus ? Theme.hover : "transparent"
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 2; visible: nav.index === dialog.tab; color: Theme.accent }
                    }
                }
            }
        }
        RowLayout {
            visible: !!dialog.detailTitle
            IconButton { glyph: "next"; rotation: 180; hint: "返回分析"; onClicked: dialog.back() }
            Heading { text: dialog.detailTitle; Layout.fillWidth: true }
            Caption { text: dialog.analysis.matches + " 条消息" }
        }
        Rule {}
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            readonly property bool waiting: dialog.analysis.statsBusy
            readonly property bool noDirection: dialog.unidentified && dialog.tab === 2
            UiText {
                anchors.centerIn: parent
                color: Theme.secondary
                visible: parent.waiting || !!dialog.analysis.error || !dialog.stats.total || parent.noDirection
                text: dialog.analysis.error || (parent.waiting ? "正在统计聊天记录…" : parent.noDirection
                    ? "无法确认消息发送方，暂不统计发起比例和回复时间。" : "这段时间没有可统计的消息")
            }
            Flickable {
                id: scroll
                objectName: "analysisScroll"
                visible: !parent.waiting && !parent.noDirection && !dialog.analysis.error && !!dialog.stats.total && !dialog.detailTitle
                anchors.fill: parent
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: page.height + 8
                ScrollBar.vertical: ScrollBar { x: scroll.width + 3 }
                Loader {
                    id: page
                    width: scroll.width - 12
                    active: !!dialog.stats.total && dialog.visible && !(dialog.unidentified && dialog.tab === 2)
                    sourceComponent: [overview, trends, interaction, contentPage, timeline][dialog.tab]
                }
            }
            ListView {
                id: details
                objectName: "analysisDetails"
                visible: !!dialog.detailTitle
                anchors.fill: parent
                clip: true
                spacing: 7
                model: dialog.analysis.detailModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    required property var detail
                    width: ListView.view.width - 12
                    height: detailBody.implicitHeight + 43
                    color: detail.focus ? Theme.selected : Theme.field
                    radius: 5
                    Caption { x: 12; y: 7; text: detail.sender + "    " + detail.time }
                    UiText { id: detailBody; x: 12; y: 29; width: parent.width - 24; text: detail.text; wrapMode: Text.Wrap; elide: Text.ElideNone }
                }
                footer: Row {
                    spacing: 12
                    visible: dialog.analysis.matches > details.count
                    Button {
                        objectName: "analysisMore"
                        text: dialog.analysis.detailsBusy ? "正在读取…" : dialog.analysis.detailError ? "重试" : "加载更多"
                        enabled: !dialog.analysis.detailsBusy
                        onClicked: dialog.analysis.moreDetails()
                    }
                    Caption { anchors.verticalCenter: parent.verticalCenter; text: dialog.analysis.detailError; color: Theme.warning }
                }
            }
        }
        Caption {
            visible: !dialog.detailTitle && !!dialog.stats.total
            text: "按本地时间统计，排除系统消息和无有效日期的记录。" + (dialog.incomplete
                ? "其中 " + dialog.stats.unknown + " 条发送方未知，计入总量，不归入双方。" : "")
        }
    }
}
