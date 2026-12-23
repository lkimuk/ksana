#include "service/ChatInsights.h"
#include "service/ChatEmoticons.h"

#include <QDateTime>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>
#include <array>
#include <numeric>
#include <utility>

namespace ksana::ui {
namespace {
using Hours = std::array<int, 24>;
QVariantList hourValues(const Hours& hours)
{
    QVariantList values;
    for (int count : hours) values.append(count);
    return values;
}

struct Regions {
    QMap<QString, int> provinces, cities;
    int missing = 0;
    void add(QString province, QString city) {
        province = province.simplified();
        city = city.simplified();
        if (province.isEmpty() && city.isEmpty()) { ++missing; return; }
        static const QRegularExpression suffix("(壮族自治区|回族自治区|维吾尔自治区|自治区|特别行政区|省|市)$");
        province.remove(suffix);
        if (!province.isEmpty()) ++provinces[province];
        const auto name = province.isEmpty() || city.startsWith(province) ? city
            : city.isEmpty() ? province : province + " · " + city;
        ++cities[name];
    }
    QVariantMap result() const {
        auto names = cities.keys();
        std::stable_sort(names.begin(), names.end(), [this](const auto& a, const auto& b) { return cities.value(a) > cities.value(b); });
        QVariantList rows;
        for (const auto& name : names) rows.append(QVariantMap{{"label", name}, {"total", cities.value(name)}});
        QVariantMap map;
        for (auto it = provinces.begin(); it != provinces.end(); ++it) map.insert(it.key(), it.value());
        return {{"regions", rows}, {"provinces", map}, {"noRegion", missing}};
    }
};

QVariantMap point(const QString& label, int total)
{
    return {{"label", label}, {"total", total}};
}

QDate monthOf(QDate date) { return {date.year(), date.month(), 1}; }

// Keep identical display names distinct without revealing account IDs in charts.
template<typename Rows>
void distinguishNames(Rows& rows)
{
    QHash<QString, int> counts, seen;
    for (const auto& row : std::as_const(rows)) ++counts[row.label];
    for (auto& row : rows) {
        if (counts.value(row.label) > 1) {
            const int number = ++seen[row.label];
            row.label += QStringLiteral(" · %1").arg(number);
        }
    }
}

struct Conversation {
    QString id, label;
    QUrl avatar;
    QDate last;
    int total = 0, days = 0;
    QVariantMap row(QDate end) const {
        return {{"id", id}, {"label", label}, {"avatar", avatar}, {"total", total}, {"days", days},
                {"last", last.toString(Qt::ISODate)}, {"gap", last.daysTo(end)}};
    }
};

// Adjacent-year flows are counts of distinct contacts, not counts of messages.
QVariantList transitions(const QHash<QString, int>& before, const QHash<QString, int>& after)
{
    int counts[4][4]{};
    for (auto it = before.begin(); it != before.end(); ++it) ++counts[it.value()][after.value(it.key(), 3)];
    for (auto it = after.begin(); it != after.end(); ++it) if (!before.contains(it.key())) ++counts[3][it.value()];
    QVariantList result;
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) {
        if (counts[i][j]) result.append(QVariantMap{{"from", i}, {"to", j}, {"total", counts[i][j]}});
    }
    return result;
}
} // namespace

void GroupDirectory::add(const core::chat_contact_profile& contact, const QString& roomName, bool listed)
{
    const auto id = QString::fromStdString(contact.username);
    if (id.isEmpty() || byId.contains(id)) return;
    const int index = int(members.size());
    byId.insert(id, index);
    auto name = roomName.isEmpty() ? QString::fromStdString(contact.display_name) : roomName;
    if (name.isEmpty()) name = id;
    members.append({id, id == self ? QStringLiteral("我") : name, QString::fromStdString(contact.province),
        QString::fromStdString(contact.city), listed});
    for (const auto& alias : {id, roomName, QString::fromStdString(contact.nickname), name}) {
        if (alias.isEmpty()) continue;
        const auto previous = byName.value(alias, index);
        byName.insert(alias, previous == index ? index : -1); // Never guess between duplicate nicknames.
    }
}

void GroupDirectory::load(const core::chat_history& archive, const QString& room)
{
    self = QString::fromStdString(archive.self_username());
    for (const auto& entry : archive.room_members(room.toStdString())) {
        add(entry.contact, QString::fromStdString(entry.room_display_name), true);
    }
}

QString GroupDirectory::senderId(const core::chat_message& message) const
{
    if (message.direction_known && message.is_outgoing) return self.isEmpty() ? QStringLiteral("\x01self") : self;
    if (core::is_chat_room_username(message.sender)) return {};
    return QString::fromStdString(message.sender);
}

int GroupDirectory::identify(const core::chat_history& archive, const core::chat_message& message)
{
    const auto id = senderId(message);
    if (id.isEmpty()) return -1;
    if (!byId.contains(id)) {
        auto profile = archive.contact(id.toStdString()).value_or(core::chat_contact_profile{});
        profile.username = id.toStdString();
        add(profile, {}, false);
        if (message.direction_known && message.is_outgoing) members.last().label = "我";
    }
    return byId.value(id);
}

void GroupDirectory::finish()
{
    distinguishNames(members);
}

QVariantMap groupStats(const ActivityLog& rows, const GroupDirectory& directory, int range,
    QDate today, const std::atomic_bool& canceled)
{
    auto stats = summarizeActivity(rows, range, today, true, &canceled);
    if (!stats.value("total").toInt() || canceled.load()) return stats;
    const auto first = QDate::fromString(stats.value("from").toString(), Qt::ISODate);
    const auto last = QDate::fromString(stats.value("to").toString(), Qt::ISODate);
    struct Speaker { int count = 0, days = 0; QDate last; Hours hours{}; };
    QVector<Speaker> speakers(directory.members.size());
    QMap<QDate, int> daily;
    int unidentified = 0, peak = 0;
    for (const auto& item : rows) {
        if (canceled.load()) return {};
        const auto stamp = QDateTime::fromMSecsSinceEpoch(item.timeMs);
        const auto day = stamp.date();
        if (day < first || day > last) continue;
        if (item.member < 0) { ++unidentified; continue; }
        auto& speaker = speakers[item.member];
        ++speaker.count;
        ++speaker.hours[stamp.time().hour()];
        if (speaker.last != day) {
            ++speaker.days;
            speaker.last = day;
            peak = std::max(peak, ++daily[day]);
        }
    }
    QVector<int> order;
    int listed = 0, participating = 0;
    Regions regions;
    for (int i = 0; i < speakers.size(); ++i) {
        const auto& person = directory.members.at(i);
        if (person.listed) {
            ++listed;
            if (speakers.at(i).count) ++participating;
            regions.add(person.province, person.city);
        }
        if (speakers.at(i).count) order.append(i);
    }
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (speakers.at(a).count != speakers.at(b).count) return speakers.at(a).count > speakers.at(b).count;
        return directory.members.at(a).id < directory.members.at(b).id;
    });
    QVariantList ranking, series;
    for (int index : order) {
        const auto& person = directory.members.at(index);
        const auto& speaker = speakers.at(index);
        ranking.append(QVariantMap{{"member", index}, {"label", person.label}, {"total", speaker.count},
            {"days", speaker.days}, {"hours", hourValues(speaker.hours)}, {"last", speaker.last.toString(Qt::ISODate)}});
    }
    for (auto d = first; d <= last; d = d.addDays(1)) series.append(point(d.toString(Qt::ISODate), daily.value(d)));
    stats.insert(regions.result());
    stats.insert(QVariantMap{{"members", ranking}, {"speakers", ranking.size()}, {"unidentified", unidentified},
        {"listed", listed}, {"participating", participating}, {"dailySpeakers", series}, {"peakSpeakers", peak}});
    return stats;
}

GroupLinks groupLinks(const core::chat_history& archive, const QString& room, const GroupDirectory& directory,
    const QString& root, const QString& stickerDb, int range, QDate today, const std::atomic_bool& canceled)
{
    const auto [start, end] = analysisRange(range, today);
    using Pair = QPair<int, int>;
    struct Link { QVector<int> positions; int quotes = 0, mentions = 0; };
    QMap<Pair, Link> links;
    QMap<QString, QVector<int>> stickers;
    QMap<QString, QString> samples;
    static const QRegularExpression validThumb(QStringLiteral("^[a-f0-9]{32}$"));
    static const QRegularExpression mention(QStringLiteral(R"((?<![\p{L}\p{N}_.+%-])[@＠]([^\s@＠，。！？、,!?：:;；]{1,64})(?=$|[\s，。！？、,!?：:;；]))"),
        QRegularExpression::UseUnicodePropertiesOption);
    archive.visit_activity(room.toStdString(), true, [&](std::size_t pos, const auto& message) {
        if (canceled.load()) return false;
        if (message.create_time_ms <= 0 || message.kind == core::chat_message_kind::system) return true;
        if (message.local_type == 47 || (message.app && message.app->kind == core::chat_message_app_kind::sticker)) {
            const auto xml = QString::fromStdString(message.content);
            auto id = stickerIds(xml).value(0);
            QString sample = xml;
            if (id.isEmpty() && message.app) {
                const auto thumb = QString::fromStdString(message.app->thumb_md5).toLower();
                if (validThumb.match(thumb).hasMatch()) {
                    id = thumb;
                    sample = QStringLiteral("<emoji md5=\"%1\"/>").arg(thumb);
                }
            }
            if (!id.isEmpty()) {
                stickers[id].append(int(pos));
                if (!samples.contains(id)) samples.insert(id, sample);
            }
            return true;
        }
        const int sender = directory.byId.value(directory.senderId(message), -1);
        if (sender < 0) return true;
        int quoted = -1;
        QString text;
        if (message.local_type == 1) text = QString::fromStdString(message.content);
        if (message.reference) {
            quoted = directory.byId.value(QString::fromStdString(message.reference->source_username), -1);
            if (message.app) text = QString::fromStdString(message.app->title);
        }
        QSet<int> targets;
        if (quoted >= 0) targets.insert(quoted);
        auto matches = mention.globalMatch(text);
        while (matches.hasNext()) {
            const auto name = matches.next().captured(1);
            if (name == "所有人" || name == "全体成员") continue;
            const int member = directory.byName.value(name, -1);
            if (member >= 0) targets.insert(member);
        }
        targets.remove(sender);
        for (const int target : targets) {
            auto& link = links[{sender, target}];
            link.positions.append(int(pos));
            ++(target == quoted ? link.quotes : link.mentions);
        }
        return true;
    }, start.startOfDay().toMSecsSinceEpoch(), end.addDays(1).startOfDay().toMSecsSinceEpoch());
    GroupLinks result;
    if (canceled.load()) return result;
    auto pairs = links.keys();
    std::stable_sort(pairs.begin(), pairs.end(), [&](Pair a, Pair b) {
        return links.constFind(a)->positions.size() > links.constFind(b)->positions.size();
    });
    for (const auto& pair : pairs) {
        const auto& link = *links.constFind(pair);
        const auto key = QStringLiteral("edge:%1:%2").arg(pair.first).arg(pair.second);
        result.positions.insert(key, link.positions);
        result.edges.append(QVariantMap{{"from", pair.first}, {"to", pair.second}, {"lookup", key},
            {"source", directory.members.at(pair.first).label}, {"target", directory.members.at(pair.second).label},
            {"total", link.positions.size()}, {"quotes", link.quotes}, {"mentions", link.mentions}});
        if (result.edges.size() == 50) break;
    }
    auto ids = stickers.keys();
    std::stable_sort(ids.begin(), ids.end(), [&](const auto& a, const auto& b) {
        return stickers.constFind(a)->size() > stickers.constFind(b)->size();
    });
    ChatEmoticons images(root, stickerDb);
    for (const auto& id : ids) {
        if (canceled.load() || result.stickers.size() == 30) break;
        const auto sticker = images.resolve(samples.value(id));
        const auto key = "sticker:" + id;
        result.positions.insert(key, stickers.value(id));
        result.stickers.append(QVariantMap{{"lookup", key}, {"total", stickers.value(id).size()},
            {"label", sticker.caption.isEmpty() ? "表情包 · " + id.left(6) : sticker.caption}, {"image", sticker.image.url}});
    }
    return result;
}

QVariantMap globalStats(const core::chat_history& archive, const QVector<ChatConversationListEntry>& conversations,
    int range, QDate today, const std::atomic_bool& canceled)
{
    const auto [start, end] = analysisRange(range, today);
    const auto until = today.addDays(1).startOfDay().toMSecsSinceEpoch();
    const auto self = QString::fromStdString(archive.self_username());
    QDate first, last;
    QSet<QDate> days;
    QSet<int> available;
    QMap<int, Hours> hours;
    QMap<int, QHash<int, int>> annual;
    QMap<QDate, int> active, added;
    QVector<Conversation> contacts, groups, dormant;
    Regions regions;
    int direct = 0, rooms = 0, other = 0;
    for (const auto& chat : conversations) {
        if (canceled.load()) return {};
        const bool personal = !chat.group && chat.id != self && !chat.id.startsWith("gh_") &&
            chat.id != "filehelper" && chat.id != "weixin" && chat.id != "fmessage" && chat.id != "newsapp";
        Conversation row{chat.id, chat.title, chat.avatarUrl};
        QDate earliest, previousMonth;
        archive.visit_timeline(chat.id.toStdString(), [&](qint64 time, int type) {
            if (canceled.load() || time >= until) return false;
            if (time <= 0 || type == 10000 || type == 10002) return true;
            const auto stamp = QDateTime::fromMSecsSinceEpoch(time);
            const auto date = stamp.date();
            if (!date.isValid()) return true;
            available.insert(date.year());
            if (!earliest.isValid()) earliest = date;
            if (date < start || date > end) return true;
            if (!first.isValid() || date < first) first = date;
            if (!last.isValid() || date > last) last = date;
            days.insert(date);
            ++hours[date.year()][stamp.time().hour()];
            if (row.last != date) ++row.days;
            row.last = date;
            ++row.total;
            if (personal) {
                const auto month = monthOf(date);
                if (previousMonth != month) ++active[month];
                previousMonth = month;
                ++annual[date.year()][int(contacts.size())];
            }
            return true;
        });
        if (!row.total) continue;
        if (personal) {
            direct += row.total;
            if (earliest >= start) ++added[monthOf(earliest)];
            contacts.append(row);
            const auto profile = archive.contact(chat.id.toStdString());
            if (profile) regions.add(QString::fromStdString(profile->province), QString::fromStdString(profile->city));
            else ++regions.missing;
        } else if (chat.group) {
            rooms += row.total;
            groups.append(row);
        } else other += row.total;
    }
    distinguishNames(contacts);
    distinguishNames(groups);
    for (const auto& row : std::as_const(contacts)) if (row.last.daysTo(end) >= 90) dormant.append(row);
    auto years = available.values();
    std::sort(years.begin(), years.end(), std::greater<int>());
    QVariantList choices;
    for (int year : years) choices.append(year);
    QVariantMap stats{{"years", choices}, {"total", direct + rooms + other}};
    if (!first.isValid() || canceled.load()) return stats;
    const auto a = range ? start : first;
    const auto b = range ? end : last;
    QVariantList yearly, matrix, rankings, flows, monthly, newContacts;
    QHash<QString, int> previous;
    for (int year = a.year(); year <= b.year(); ++year) {
        const auto& counts = hours[year];
        yearly.append(point(QString::number(year), std::accumulate(counts.begin(), counts.end(), 0)));
        matrix.append(QVariantMap{{"label", QString::number(year)}, {"hours", hourValues(counts)}});
        const auto& totals = annual[year];
        auto indices = totals.keys();
        std::sort(indices.begin(), indices.end(), [&](int l, int r) {
            return totals[l] == totals[r] ? contacts.at(l).id < contacts.at(r).id : totals[l] > totals[r];
        });
        QHash<QString, int> tiers;
        QVariantList top;
        for (int index : indices) {
            const auto& row = contacts.at(index);
            const int rank = int(tiers.size()) + 1;
            tiers.insert(row.id, rank <= 5 ? 0 : rank <= 20 ? 1 : 2);
            if (rank <= 5) top.append(QVariantMap{{"id", row.id}, {"label", row.label}, {"total", totals[index]}});
        }
        rankings.append(QVariantMap{{"year", year}, {"top", top}});
        if (year > a.year()) flows.append(QVariantMap{{"year", year}, {"links", transitions(previous, tiers)}});
        previous = std::move(tiers);
    }
    for (auto month = monthOf(a); month <= b; month = month.addMonths(1)) {
        const auto label = month.toString("yyyy-MM");
        monthly.append(point(label, active.value(month)));
        newContacts.append(point(label, added.value(month)));
    }
    const auto list = [end](QVector<Conversation>& data, bool oldest = false) {
        std::sort(data.begin(), data.end(), [oldest](const Conversation& l, const Conversation& r) {
            if (oldest && l.last != r.last) return l.last < r.last;
            return l.total == r.total ? l.id < r.id : l.total > r.total;
        });
        QVariantList rows;
        for (const auto& row : data) {
            rows.append(row.row(end));
            if (!oldest && rows.size() == 20) break;
        }
        return rows;
    };
    stats.insert(regions.result());
    stats.insert(QVariantMap{{"from", a.toString(Qt::ISODate)}, {"to", b.toString(Qt::ISODate)},
        {"until", end.toString(Qt::ISODate)}, {"active", days.size()}, {"direct", direct}, {"rooms", rooms}, {"other", other},
        {"contactCount", contacts.size()}, {"groupCount", groups.size()}, {"contacts", list(contacts)}, {"groups", list(groups)},
        {"dormant", list(dormant, true)}, {"yearly", yearly}, {"yearHours", matrix}, {"rankings", rankings},
        {"flows", flows}, {"monthly", monthly}, {"newContacts", newContacts}});
    return stats;
}

} // namespace ksana::ui
