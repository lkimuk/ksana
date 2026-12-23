pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: dialog
    objectName: "chatAnalysisDialog"
    required property var analysis
    property bool globalMode: false
    readonly property bool group: analysis.group
    readonly property string peerLabel: group ? "其他成员" : "对方"
    readonly property bool noDirection: !group && !globalMode && unidentified && tab === 2
    readonly property var tabs: globalMode ? ["概览", "联系趋势", "会话排行", "历年变化", "地域分布"]
        : group ? ["概览", "聊天趋势", "群成员", "内容分析", "时光轴", "互动关系", "地域分布"]
                : ["概览", "聊天趋势", "互动习惯", "内容分析", "时光轴"]
    signal inspect(string conversationId, int range)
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
    function loadPage() {
        if (globalMode || !stats.total) return
        if (tab === 3) analysis.loadKeywords()
        if (group && tab === 5) analysis.loadLinks()
    }
    onTabChanged: {
        if (tab !== 3 && !globalMode && analysis && (analysis.searching || analysis.literalResult.label)) analysis.searchText("")
        loadPage()
        scroll.contentY = 0
    }
    Connections {
        target: dialog.analysis
        function onDismissed() { dialog.close() }
        function onStatsChanged() {
            scroll.contentY = 0
            dialog.loadPage()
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
        property string keyPrefix: "analysisChoice"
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
                objectName: selector.keyPrefix + index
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
            Caption { text: dialog.peerLabel; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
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
                UiText { text: typeRow.modelData.label; Layout.preferredWidth: 68 }
                Item {
                    Layout.fillWidth: true
                    implicitHeight: 10
                    SplitBar { width: parent.width * typeRow.share; mine: typeRow.modelData.me; peer: typeRow.modelData.peer; unknown: typeRow.modelData.unknown; height: 10 }
                }
                UiText { text: typeRow.modelData.me; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { text: typeRow.modelData.peer; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { visible: dialog.incomplete; text: typeRow.modelData.unknown; Layout.preferredWidth: 65; horizontalAlignment: Text.AlignRight }
                UiText { text: dialog.pct(typeRow.modelData.total, dialog.stats.total); Layout.preferredWidth: 84; horizontalAlignment: Text.AlignRight }
            }
        }
    }
    Component {
        id: overview
        ColumnLayout {
            spacing: dialog.compact ? 9 : 16
            RowLayout {
                Layout.fillWidth: true
                Stat { label: dialog.group ? "发言人数" : dialog.analysis.range ? "记录跨度" : "首条记录至今"; value: dialog.group ? dialog.stats.speakers + " 人" : dialog.stats.span + " 天" }
                Stat { label: "消息总数"; value: String(dialog.stats.total) }
                Stat { label: "活跃天数"; value: dialog.stats.active + " 天" }
                Stat { label: "最长连续聊天"; value: dialog.stats.streak + " 天" }
            }
            ColumnLayout {
                spacing: 7
                visible: !dialog.unidentified
                PairLabel {
                    leftText: "我   " + dialog.stats.me + " 条   " + dialog.pct(dialog.stats.me, dialog.stats.total)
                    rightText: dialog.peerLabel + "   " + dialog.stats.peer + " 条   " + dialog.pct(dialog.stats.peer, dialog.stats.total)
                }
                SplitBar { Layout.fillWidth: true; mine: dialog.stats.me ?? 0; peer: dialog.stats.peer ?? 0; unknown: dialog.stats.unknown ?? 0 }
            }
            Rule {}
            ActivityPlot {
                Layout.fillWidth: true
                peerLabel: dialog.peerLabel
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
                peerLabel: dialog.peerLabel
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
                peerLabel: dialog.peerLabel
                totalsOnly: dialog.incomplete
                points: dialog.stats[["daily", "weekly", "monthly", "yearly"][dialog.period]] ?? []
                plotHeight: dialog.group ? (dialog.compact ? 104 : 124) : (dialog.compact ? 136 : 192)
            }
            ActivityPlot {
                visible: dialog.group
                Layout.fillWidth: true; totalsOnly: true; mode: "area"; totalLabel: "人数"
                title: "每日发言人数 · 单日最多 " + (dialog.stats.peakSpeakers ?? 0) + " 人"
                points: dialog.stats.dailySpeakers ?? []; plotHeight: dialog.compact ? 100 : 118
            }
            Rule {}
            RowLayout {
                Heading { text: "每周活跃时段"; Layout.fillWidth: true }
                Caption { text: grid.hoverText }
                Caption { text: "少" }
                Repeater {
                    model: [Theme.heatmap0, Theme.heatmap1, Theme.heatmap2, Theme.heatmap3, Theme.heatmap4]
                    delegate: Rectangle { required property color modelData; implicitWidth: 11; implicitHeight: 11; radius: 2; color: modelData }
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
                        height: dialog.compact || dialog.group ? 16 : 22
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
        id: groupMembers
        ColumnLayout {
            id: members
            property int mode: 0
            spacing: 12
            RowLayout {
                Switcher {
                    options: ["发言排行", "活跃时段"]
                    selected: members.mode
                    onPicked: value => members.mode = value
                }
                Item { Layout.fillWidth: true }
                Caption { text: "发言 " + dialog.stats.speakers + " 人   ·   单日最多 " + dialog.stats.peakSpeakers + " 人" }
            }
            InsightShare {
                visible: members.mode === 0 && !!dialog.stats.listed
                title: "名册成员参与度"; unit: "人"
                labels: ["有发言", "未见发言"]
                counts: [dialog.stats.participating ?? 0, (dialog.stats.listed ?? 0) - (dialog.stats.participating ?? 0)]
                note: "按本地名册中的成员计算，历史发言人可能已不在名册中。"
            }
            Caption { visible: !dialog.stats.listed && members.mode === 0; text: "没有本地群名册，仅统计可识别的发言人，无法计算全群参与率。" }
            Rule {}
            Caption { visible: !dialog.stats.speakers; text: "这段时间没有可识别的发言人。" }
            InsightRanks {
                visible: members.mode === 0 && rows.length > 0; members: true
                rows: dialog.stats.members ?? []; total: dialog.stats.total ?? 0
                onChosen: entry => { dialog.detailTitle = entry.label + " 的发言"; dialog.analysis.showMember(entry.member) }
            }
            InsightMatrix { visible: members.mode === 1 && rows.length > 0; rows: dialog.stats.members ?? []; title: "成员 × 小时 · 消息数" }
        }
    }
    Component {
        id: groupRelations
        ColumnLayout {
            id: relations
            property int mode: 0
            spacing: 12
            RowLayout {
                Switcher {
                    options: ["成员互动", "表情包排行"]
                    selected: relations.mode
                    onPicked: value => relations.mode = value
                }
                Item { Layout.fillWidth: true }
                Caption { text: relations.mode ? "按可识别的表情标识合并 · 最多 30 个" : "同一消息对同一成员只计一次，优先计作引用。" }
            }
            Caption {
                visible: !relations.mode; Layout.fillWidth: true; wrapMode: Text.Wrap
                text: "只统计能识别目标的引用和唯一匹配的 @ 文本，不根据发言先后推断回复。重名、缺失昵称等可能导致遗漏。"
            }
            Caption {
                visible: dialog.analysis.linksBusy || !!dialog.analysis.linksError || !(relations.mode ? dialog.analysis.stickers : dialog.analysis.edges).length
                text: dialog.analysis.linksError || (dialog.analysis.linksBusy ? "正在本地分析互动…" : relations.mode ? "没有可识别的表情包。" : "没有可确认的成员互动。")
            }
            Button { visible: !!dialog.analysis.linksError; text: "重试"; onClicked: dialog.analysis.loadLinks() }
            GroupConnections {
                visible: !relations.mode && edges.length > 0
                edges: dialog.analysis.edges
                onChosen: edge => { dialog.detailTitle = edge.source + " → " + edge.target; dialog.analysis.showKeyword(edge.lookup) }
            }
            Repeater {
                model: relations.mode ? dialog.analysis.stickers : []
                delegate: AbstractButton {
                    id: sticker
                    required property var modelData
                    required property int index
                    objectName: "stickerRow" + index
                    text: modelData.label; Layout.fillWidth: true; implicitHeight: 46; padding: 4; hoverEnabled: true
                    background: Rectangle { color: sticker.hovered || sticker.visualFocus ? Theme.hover : "transparent"; radius: 5 }
                    onClicked: { dialog.detailTitle = text; dialog.analysis.showKeyword(modelData.lookup) }
                    contentItem: RowLayout {
                        spacing: 12
                        Caption { text: sticker.index + 1; Layout.preferredWidth: 28 }
                        Image {
                            source: sticker.modelData.image; asynchronous: true; sourceSize: Qt.size(80, 80)
                            Layout.preferredWidth: 38; Layout.preferredHeight: 38; fillMode: Image.PreserveAspectFit
                            Glyph { anchors.centerIn: parent; visible: parent.status !== Image.Ready; name: "smile" }
                        }
                        UiText { text: sticker.text; Layout.preferredWidth: 185 }
                        Item {
                            Layout.fillWidth: true; implicitHeight: 9
                            Rectangle { height: parent.height; width: parent.width * sticker.modelData.total / (dialog.analysis.stickers[0]?.total ?? 1); color: Theme.chartMe; radius: 2 }
                        }
                        UiText { text: sticker.modelData.total + " 次"; Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight }
                        Glyph { name: "next"; size: 14 }
                    }
                }
            }
        }
    }
    Component {
        id: accountOverview
        ColumnLayout {
            spacing: dialog.compact ? 10 : 16
            RowLayout {
                Stat { label: "消息总数"; value: String(dialog.stats.total) }
                Stat { label: "活跃天数"; value: dialog.stats.active + " 天" }
                Stat { label: "个人会话"; value: dialog.stats.contactCount + " 个" }
                Stat { label: "群聊"; value: dialog.stats.groupCount + " 个" }
            }
            Rule {}
            InsightShare {
                title: "消息来源"; unit: "条"
                labels: ["个人会话", "群聊", "其他会话"]
                counts: [dialog.stats.direct ?? 0, dialog.stats.rooms ?? 0, dialog.stats.other ?? 0]
                note: "已识别的公众号、文件传输助手和本人会话等归为其他，不参与联系人排行。"
            }
            Rule {}
            ActivityPlot {
                Layout.fillWidth: true; totalsOnly: true; mode: "bars"; totalLabel: "消息数"
                title: "历年消息总量"; points: dialog.stats.yearly ?? []; plotHeight: dialog.compact ? 112 : 210
            }
        }
    }
    Component {
        id: contactTrends
        ColumnLayout {
            spacing: 14
            ActivityPlot { Layout.fillWidth: true; totalsOnly: true; totalLabel: "人数"; title: "每月活跃联系人"; points: dialog.stats.monthly ?? []; plotHeight: 128 }
            ActivityPlot { Layout.fillWidth: true; totalsOnly: true; totalLabel: "人数"; title: "每月首次联系人数"; mode: "bars"; points: dialog.stats.newContacts ?? []; plotHeight: 116 }
            Caption { text: "每月按个人会话去重。首次联系以全部本地记录中的首条有效消息为准，不代表添加好友的日期。" }
            Rule {}
            InsightMatrix { rows: dialog.stats.yearHours ?? []; title: "年份 × 小时 · 全部消息数" }
        }
    }
    Component {
        id: conversationRanks
        ColumnLayout {
            id: conversations
            property int mode: 0
            spacing: 12
            RowLayout {
                Switcher {
                    options: ["联系人", "群聊", "久未联系"]
                    selected: conversations.mode
                    onPicked: value => conversations.mode = value
                }
                Item { Layout.fillWidth: true }
                Caption { text: conversations.mode === 2 ? "截至 " + dialog.stats.until + "，至少 90 天无消息" : "按消息数排序 · 最多 20 个 · 占同类消息比例" }
            }
            Caption { visible: conversations.mode === 2; text: "仅列出所选区间内曾联系的个人会话，按最后联系日期从早到晚排列。" }
            Caption { visible: !accountRanks.rows.length; text: "这段时间没有符合条件的会话。" }
            InsightRanks {
                id: accountRanks
                visible: rows.length > 0; oldest: conversations.mode === 2
                rows: [dialog.stats.contacts, dialog.stats.groups, dialog.stats.dormant][conversations.mode] ?? []
                total: (conversations.mode === 1 ? dialog.stats.rooms : dialog.stats.direct) ?? 0
                onChosen: entry => dialog.inspect(entry.id, dialog.analysis.range)
            }
        }
    }
    Component {
        id: annualChange
        ContactHistory { stats: dialog.stats; onInspect: (id, year) => dialog.inspect(id, year) }
    }
    Component {
        id: geography
        InsightRegions { stats: dialog.stats; group: dialog.group; compact: dialog.compact }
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
                            Caption { text: (replyRow.index ? "对方  " : "我  ") + dialog.pct(parent.amount, parent.total); Layout.preferredWidth: 88; horizontalAlignment: Text.AlignRight }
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
            property int pageNumber: 0
            property bool containsMode: false
            property int category: -1
            readonly property string query: search.text.trim()
            readonly property bool literal: mode === 0 && containsMode && !!query
            readonly property var ranking: dialog.analysis.indexed ? dialog.analysis.wordPage(query, pageNumber)
                : ({ rows: [], count: 0, page: 0, pages: 1 })
            readonly property var groupRow: dialog.analysis.expressions[category] ?? null
            readonly property var items: {
                if (mode === 0) {
                    if (!literal) return ranking.rows
                    const hit = dialog.analysis.literalResult
                    return hit.label === query ? [hit] : []
                }
                if (mode === 7) return groupRow ? groupRow.variants : dialog.analysis.expressions
                return [dialog.analysis.topics, dialog.analysis.collocations, dialog.analysis.emoji,
                    dialog.analysis.phrases, dialog.analysis.people, dialog.analysis.places][mode - 1]
            }
            readonly property var hints: [literal ? "按原文连续匹配计次，不参与分词排名。" : query ? "显示该词在所选时间内的完整排名。" : "按出现次数排序，连续笑声等常见重复表达合并计次。",
                "按词频、消息覆盖和词语共现综合排序，条形长度表示实际出现次数。",
                "在不同消息中反复出现的连续短语，可来自较长的句子。", "含可识别的微信内置表情。",
                "至少两条消息重复使用的完整短句，忽略首尾标点。", "结合 @、本地称呼、词性和上下文筛选，不代表身份确认。",
                "按常见地名和地址后缀匹配，可能有遗漏或误判。",
                groupRow ? "按原表达分列，点选查看对应消息。" : "按常见说法归类，重叠时只计最长表达。点选查看明细。"]
            readonly property int peak: items.reduce((max, row) => Math.max(max, row.total), 1)
            function refreshSearch() {
                delay.stop()
                dialog.analysis.searchText("")
                if (literal && dialog.analysis.indexed) delay.restart()
            }
            onQueryChanged: { pageNumber = 0; refreshSearch() }
            onContainsModeChanged: refreshSearch()
            onModeChanged: { category = -1; refreshSearch() }
            Connections {
                target: dialog.analysis
                function onKeywordsChanged() {
                    ranks.category = -1
                    ranks.pageNumber = 0
                    ranks.refreshSearch()
                }
            }
            Timer {
                id: delay
                interval: 300
                onTriggered: if (ranks.literal) dialog.analysis.searchText(ranks.query)
            }
            spacing: 12
            TypeRows {}
            Rule {}
            Switcher {
                objectName: "contentRankingOptions"
                options: ["高频词", "热门话题", "常用短语", "常用 Emoji", "口头禅", "人名候选", "地点候选", "表达归类"]
                selected: ranks.mode
                onPicked: value => ranks.mode = value
            }
            RowLayout {
                visible: ranks.mode === 0 && dialog.analysis.indexed
                Layout.fillWidth: true
                spacing: 10
                SearchBox {
                    id: search
                    objectName: "wordSearch"
                    Layout.preferredWidth: 240
                    Accessible.name: ranks.containsMode ? "搜索消息中的连续文字" : "搜索完整词语"
                    placeholderText: text.length || preeditText.length ? "" : ranks.containsMode ? "搜索消息中的连续文字" : "搜索完整词语，如“我爱你”"
                    onAccepted: if (ranks.literal) { delay.stop(); dialog.analysis.searchText(ranks.query) }
                }
                Switcher {
                    options: ["精确匹配", "原文包含"]
                    keyPrefix: "wordMatch"
                    selected: ranks.containsMode ? 1 : 0
                    onPicked: value => ranks.containsMode = value === 1
                }
                Item { Layout.fillWidth: true }
                Caption {
                    visible: !ranks.literal
                    text: "共 " + ranks.ranking.count + " 个词"
                }
                RowLayout {
                    visible: !ranks.query && ranks.ranking.pages > 1
                    IconButton {
                        glyph: "next"; rotation: 180; hint: "上一页"; enabled: ranks.ranking.page > 0
                        onClicked: ranks.pageNumber = ranks.ranking.page - 1
                    }
                    UiText { text: (ranks.ranking.page + 1) + " / " + ranks.ranking.pages }
                    IconButton {
                        objectName: "wordNext"
                        glyph: "next"; hint: "下一页"; enabled: ranks.ranking.page + 1 < ranks.ranking.pages
                        onClicked: ranks.pageNumber = ranks.ranking.page + 1
                    }
                }
            }
            RowLayout {
                visible: ranks.mode === 7 && !!ranks.groupRow
                Layout.fillWidth: true
                IconButton { objectName: "expressionBack"; glyph: "next"; rotation: 180; hint: "返回表达归类"; onClicked: ranks.category = -1 }
                Heading { text: ranks.groupRow?.label ?? "" }
                Caption { text: (ranks.groupRow?.total ?? 0) + " 次"; Layout.fillWidth: true }
                Button {
                    objectName: "expressionMessages"
                    text: "查看全部原文"
                    onClicked: {
                        dialog.detailTitle = ranks.groupRow.label
                        dialog.analysis.showKeyword(ranks.groupRow.lookup)
                    }
                }
            }
            RowLayout {
                visible: !ranks.items.length && !dialog.analysis.keywordError
                Caption {
                    text: dialog.analysis.keywordsBusy ? "正在本地分析内容…"
                        : ranks.literal ? (delay.running || dialog.analysis.searching ? "正在查找原文…" : dialog.analysis.searchError || "没有包含这段文字的消息")
                        : ranks.mode === 0 && ranks.query ? "没有匹配的独立词，可切换到“原文包含”查找。" : "这段时间没有符合条件的记录"
                }
                Button { visible: ranks.literal && !!dialog.analysis.searchError; text: "重试"; onClicked: ranks.refreshSearch() }
            }
            RowLayout {
                visible: !!dialog.analysis.keywordError
                Caption { text: dialog.analysis.keywordError; color: Theme.warning }
                Button { text: "重试"; onClicked: dialog.analysis.loadKeywords() }
            }
            RowLayout {
                visible: !!ranks.items.length
                Caption {
                    Layout.fillWidth: true
                    text: ranks.hints[ranks.mode]
                    wrapMode: Text.Wrap
                }
                Caption { text: "我"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { text: dialog.peerLabel; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { visible: dialog.incomplete; text: "未知"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
                Caption { text: "合计（次）"; Layout.preferredWidth: 68; horizontalAlignment: Text.AlignRight }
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
                            if (ranks.mode === 7 && !ranks.groupRow) {
                                ranks.category = word.index
                                return
                            }
                            dialog.detailTitle = word.text
                            dialog.analysis.showKeyword(word.modelData.lookup)
                        }
                        contentItem: RowLayout {
                            Caption { text: ranks.literal ? "—" : (word.modelData.rank ?? word.index + 1); Layout.preferredWidth: 52 }
                            UiText {
                                text: word.text; Layout.preferredWidth: 166; font.pixelSize: ranks.mode === 3 ? 18 : 13
                                ToolTip.text: word.text
                                ToolTip.visible: truncated && word.hovered
                                ToolTip.delay: 300
                            }
                            Item {
                                Layout.fillWidth: true
                                implicitHeight: 8
                                SplitBar {
                                    width: parent.width * sum / ranks.peak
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
            Avatar { source: dialog.analysis.avatar; label: dialog.analysis.title.slice(0,1); symbol: dialog.globalMode ? "activity" : dialog.group ? "people" : ""; size: 38 }
            ColumnLayout {
                spacing: 3
                Layout.fillWidth: true
                UiText { text: dialog.analysis.title; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.fillWidth: true }
                Caption {
                    text: (dialog.globalMode ? "当前账号" : dialog.group ? "群聊分析" : "聊天分析")
                        + (dialog.stats.total ? "    " + dialog.stats.from + " 至 " + dialog.stats.to : "")
                }
            }
            ComboBox {
                id: rangeBox
                objectName: dialog.globalMode ? "globalRange" : "analysisRange"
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
                model: dialog.tabs
                delegate: AbstractButton {
                    id: nav
                    required property int index
                    required property string modelData
                    objectName: (dialog.globalMode ? "globalTab" : "analysisTab") + index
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
            readonly property bool noDirection: dialog.noDirection
            UiText {
                anchors.centerIn: parent
                color: Theme.secondary
                visible: parent.waiting || !!dialog.analysis.error || !dialog.stats.total || parent.noDirection
                text: dialog.analysis.error || (parent.waiting ? "正在统计聊天记录…" : parent.noDirection
                    ? "无法确认消息发送方，暂不统计发起比例和回复时间。" : "这段时间没有可统计的消息")
            }
            Flickable {
                id: scroll
                objectName: dialog.globalMode ? "globalScroll" : "analysisScroll"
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
                    active: !!dialog.stats.total && dialog.visible && !dialog.noDirection
                    sourceComponent: dialog.globalMode ? [accountOverview, contactTrends, conversationRanks, annualChange, geography][dialog.tab]
                        : [overview, trends, dialog.group ? groupMembers : interaction, contentPage, timeline, groupRelations, geography][dialog.tab]
                }
            }
            ListView {
                id: details
                objectName: dialog.globalMode ? "globalDetails" : "analysisDetails"
                visible: !!dialog.detailTitle
                anchors.fill: parent
                clip: true
                spacing: 7
                model: dialog.analysis.detailModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    id: detailRow
                    required property var detail
                    width: ListView.view.width - 12
                    height: detailBody.implicitHeight + 43
                    color: detail.focus ? Theme.selected : Theme.field
                    radius: 5
                    Caption { x: 12; y: 7; width: parent.width - 24; text: detailRow.detail.sender + "    " + detailRow.detail.time }
                    UiText { id: detailBody; x: 12; y: 29; width: parent.width - 24; text: detailRow.detail.text; wrapMode: Text.Wrap; elide: Text.ElideNone }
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
            Layout.fillWidth: true
            text: dialog.globalMode ? "统计当前账号已加载的全部会话，不受搜索影响。按本地日期计算，排除系统消息和无效日期。"
                : "按本地时间统计，排除系统消息和无有效日期的记录。" + (dialog.incomplete
                  ? "其中 " + dialog.stats.unknown + " 条收发方向未知，不区分收发。" : "")
                  + (dialog.group && dialog.stats.unidentified ? "有 " + dialog.stats.unidentified + " 条无法识别成员，不计入成员排行。" : "")
        }
    }
}
