#include "service/ChatStatistics.h"
#include "service/ChatInsights.h"

#include <QDateTime>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <array>

namespace ksana::ui {
namespace {

enum Category { Text, Image, Sticker, Voice, Video, File, Link, MiniProgram, Other, CategoryCount };
const QStringList typeNames = {"文字", "图片", "表情包", "语音", "视频", "文件", "链接", "小程序", "其他"};

int category(const core::chat_message& message)
{
    if (message.local_type == 49) {
        const int type = message.app && message.app->type ? message.app->type : message.subtype;
        switch (type) {
        case 5: return Link;
        case 6: return File;
        case 8: return Sticker;
        case 33: case 36: return MiniProgram;
        case 57: return Text;
        default: return Other;
        }
    }
    switch (message.kind) {
    case core::chat_message_kind::text: return Text;
    case core::chat_message_kind::image: return Image;
    case core::chat_message_kind::emoticon: return Sticker;
    case core::chat_message_kind::voice: return Voice;
    case core::chat_message_kind::video: return Video;
    case core::chat_message_kind::file: return File;
    default: return Other;
    }
}

struct Counts {
    int me = 0, peer = 0, unknown = 0;
    void add(std::optional<bool> mine) {
        if (!mine.has_value()) ++unknown;
        else ++(*mine ? me : peer);
    }
    int total() const { return me + peer + unknown; }
    QVariantMap point(const QString& label) const {
        return {{"label", label}, {"me", me}, {"peer", peer}, {"unknown", unknown}, {"total", total()}};
    }
};

struct Replies {
    QVector<int> values[2];
    void add(bool mine, int milliseconds) { values[mine ? 0 : 1].append(milliseconds); }
    // A missing median is different from an immediate reply.
    double median(int side) {
        auto& v = values[side];
        if (v.isEmpty()) return -1;
        std::sort(v.begin(), v.end());
        return (v.at((v.size() - 1) / 2) + v.at(v.size() / 2)) / 2000.0;
    }
};

QString duration(qint64 seconds)
{
    if (seconds < 60) return QStringLiteral("%1 秒").arg(seconds);
    if (seconds < 3600) return QStringLiteral("%1 分 %2 秒").arg(seconds / 60).arg(seconds % 60);
    return QStringLiteral("%1 小时 %2 分").arg(seconds / 3600).arg(seconds / 60 % 60);
}

QDate monthOf(QDate day) { return {day.year(), day.month(), 1}; }
QDate weekOf(QDate day) { return day.addDays(1 - day.dayOfWeek()); }

// Keep zero-count periods so a break in contact occupies its actual width.
QVariantList series(const QMap<QDate, Counts>& buckets, QDate first, QDate last, int months, int days)
{
    QVariantList result;
    const auto format = months == 12 ? "yyyy" : months ? "yyyy-MM" : "yyyy-MM-dd";
    for (auto date = first; date <= last; date = months ? date.addMonths(months) : date.addDays(days)) {
        result.append(buckets.value(date).point(date.toString(format)));
    }
    return result;
}

} // namespace

ActivityLog readActivity(const core::chat_history& archive, const QString& conversation,
    const std::atomic_bool& canceled, GroupDirectory* group)
{
    ActivityLog log;
    if (group) group->load(archive, conversation);
    archive.visit_activity(conversation.toStdString(), false, [&](std::size_t position, const auto& message) {
        if (canceled.load()) return false;
        if (message.create_time_ms > 0 && message.kind != core::chat_message_kind::system) {
            log.append({message.create_time_ms, static_cast<int>(position), category(message),
                message.direction_known ? std::optional(message.is_outgoing) : std::nullopt,
                group ? group->identify(archive, message) : -1});
        }
        return true;
    });
    if (group && !canceled.load()) group->finish();
    return log;
}

QPair<QDate, QDate> analysisRange(int range, QDate today)
{
    if (range > 0) return {QDate(range, 1, 1), std::min(today, QDate(range, 12, 31))};
    if (range == -3 || range == -12) return {today.addDays(1).addMonths(range), today};
    return {QDate(1970, 1, 1), today};
}

QVariantMap summarizeActivity(const ActivityLog& log, int range, QDate today, bool group, const std::atomic_bool* canceled)
{
    const auto [start, end] = analysisRange(range, today);
    Counts messages, starts;
    std::array<Counts, 24> hours{};
    std::array<int, 168> matrix{};
    std::array<Counts, CategoryCount> types{};
    std::array<Counts, 5> bins{};
    constexpr std::array<int, 4> cutoffsMs{60000, 300000, 1800000, 3600000};
    QMap<QDate, Counts> days, weeks, months, years, monthlyStarts;
    QMap<QDate, Replies> monthlyReplies;
    QSet<int> availableYears;
    Replies replies;
    const Activity *first = nullptr, *prev = nullptr, *peak = nullptr, *streakEnd = nullptr;
    const Activity *session = nullptr, *longest = nullptr, *reunion = nullptr, *latestNight = nullptr;
    int streak = 0, best = 0, maxDay = 0, nightMinute = -1;
    qint64 longestMs = 0, maxGapMs = 0;
    QDate lastDate;
    QVariantList events;
    const auto mark = [&](const Activity* entry, const QString& title) {
        const auto stamp = QDateTime::fromMSecsSinceEpoch(entry->timeMs);
        events.append(QVariantMap{{"time", stamp.toString("yyyy-MM-dd HH:mm")},
            {"title", title}, {"position", entry->position}});
    };
    for (const auto& item : log) {
        if (canceled && canceled->load()) return {};
        const auto stamp = QDateTime::fromMSecsSinceEpoch(item.timeMs);
        const auto date = stamp.date();
        if (!date.isValid() || date > today) continue;
        availableYears.insert(date.year());
        if (date < start || date > end) continue;
        if (!first) first = &item;
        const auto month = monthOf(date);
        const int hour = stamp.time().hour();
        const auto mine = item.outgoing;
        messages.add(mine);
        hours[hour].add(mine);
        ++matrix[(date.dayOfWeek() - 1) * 24 + hour];
        types[item.category].add(mine);
        days[date].add(mine);
        weeks[weekOf(date)].add(mine);
        months[month].add(mine);
        years[QDate(date.year(), 1, 1)].add(mine);
        if (date != lastDate) {
            streak = lastDate.isValid() && lastDate.daysTo(date) == 1 ? streak + 1 : 1;
            if (streak > best) {
                best = streak;
                streakEnd = &item;
            }
            lastDate = date;
        }
        if (days[date].total() > maxDay) {
            maxDay = days[date].total();
            peak = &item;
        }
        const auto gap = prev ? item.timeMs - prev->timeMs : 0;
        if (!prev || gap > 6 * 3600000) {
            starts.add(mine);
            monthlyStarts[month].add(mine);
            session = &item;
            if (gap > maxGapMs) {
                maxGapMs = gap;
                reunion = &item;
            }
        } else if (!group && mine.has_value() && prev->outgoing.has_value() && mine != prev->outgoing) {
            // Never infer a reply across an unidentified sender. Keep exact time through bucketing.
            const int ms = static_cast<int>(gap);
            replies.add(*mine, ms);
            monthlyReplies[month].add(*mine, ms);
            bins[std::upper_bound(cutoffsMs.begin(), cutoffsMs.end(), ms) - cutoffsMs.begin()].add(mine);
        }
        if (item.timeMs - session->timeMs > longestMs) {
            longestMs = item.timeMs - session->timeMs;
            longest = session;
        }
        if (hour >= 22 || hour < 6) {
            const auto minute = ((hour + 2) % 24) * 60 + stamp.time().minute();
            if (minute > nightMinute) {
                nightMinute = minute;
                latestNight = &item;
            }
        }
        const auto count = messages.total();
        if (count == 100 || count == 1000 || count == 5000 || (count <= 100000 && count % 10000 == 0)
            || count % 100000 == 0) {
            mark(&item, QStringLiteral("第 %1 条消息").arg(count));
        }
        prev = &item;
    }
    auto sortedYears = availableYears.values();
    std::sort(sortedYears.begin(), sortedYears.end(), std::greater<int>());
    QVariantList choices;
    for (int year : sortedYears) choices.append(year);
    QVariantMap result{{"years", choices}, {"total", messages.total()}};
    if (!first) return result;
    const auto firstDate = days.firstKey();
    const auto last = days.lastKey();
    const auto a = range ? start : firstDate;
    const auto b = range ? end : last;
    mark(first, range ? "区间内首条消息" : "本地最早的消息");
    if (maxDay > 1) mark(peak, QStringLiteral("最热闹的一天 · %1 条消息").arg(maxDay));
    if (best > 1) mark(streakEnd, QStringLiteral("连续聊天 %1 天").arg(best));
    if (longest) mark(longest, QStringLiteral("最长一轮对话 · ") + duration(longestMs / 1000));
    if (!group && reunion && maxGapMs >= 86400000) mark(reunion, QStringLiteral("相隔 %1 天后再次联系").arg(maxGapMs / 86400000));
    if (latestNight) mark(latestNight, "夜间最晚的消息（22:00 至次日 06:00）");
    if (prev != first) mark(prev, range ? "区间内最后一条消息" : "最近一条消息");
    std::stable_sort(events.begin(), events.end(), [](const QVariant& l, const QVariant& r) {
        return l.toMap().value("position").toInt() < r.toMap().value("position").toInt();
    });
    QVariantList hourly, heat, media, distribution, monthlyMedian;
    int hottest = 0;
    for (int i = 0; i < 24; ++i) {
        hourly.append(hours[i].point(QStringLiteral("%1:00").arg(i, 2, 10, QChar('0'))));
        if (hours[i].total() > hours[hottest].total()) hottest = i;
    }
    for (int count : matrix) heat.append(count);
    for (int i = 0; i < CategoryCount; ++i) {
        if (types[i].total()) media.append(types[i].point(typeNames[i]));
    }
    const QStringList labels{"不足 1 分钟", "1–5 分钟", "5–30 分钟", "30–60 分钟", "1–6 小时"};
    for (int i = 0; i < 5; ++i) distribution.append(bins[i].point(labels[i]));
    for (auto d = monthOf(a); d <= b; d = d.addMonths(1)) {
        auto& month = monthlyReplies[d];
        monthlyMedian.append(QVariantMap{{"label", d.toString("yyyy-MM")},
            {"me", month.median(0)}, {"peer", month.median(1)}});
    }
    result.insert(QVariantMap{
        {"from", a.toString(Qt::ISODate)}, {"to", b.toString(Qt::ISODate)},
        {"span", firstDate.daysTo(range ? last : today) + 1}, {"active", days.size()}, {"streak", best},
        {"me", messages.me}, {"peer", messages.peer}, {"unknown", messages.unknown},
        {"startMe", starts.me}, {"startPeer", starts.peer}, {"startUnknown", starts.unknown},
        {"medianMe", replies.median(0)}, {"medianPeer", replies.median(1)},
        {"replyMe", replies.values[0].size()}, {"replyPeer", replies.values[1].size()},
        {"bins", distribution}, {"monthlyMedian", monthlyMedian}, {"events", events},
        {"hours", hourly}, {"matrix", heat}, {"maxCell", *std::max_element(matrix.begin(), matrix.end())},
        {"hottest", hottest}, {"types", media}, {"starts", series(monthlyStarts, monthOf(a), b, 1, 0)},
        {"daily", series(days, a, b, 0, 1)}, {"weekly", series(weeks, weekOf(a), b, 0, 7)},
        {"monthly", series(months, monthOf(a), b, 1, 0)}, {"yearly", series(years, QDate(a.year(), 1, 1), b, 12, 0)}
    });
    return result;
}

} // namespace ksana::ui
