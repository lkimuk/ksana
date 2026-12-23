#include "service/ChatKeywords.h"
#include "service/ChatEmoticons.h"
#include "service/ChatTerms.h"
#include "service/ChatPeople.h"
#include "service/ChatTokenizer.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QTextBoundaryFinder>
#include <algorithm>

namespace ksana::ui {
QVariantList ranked(const Counts& counts, KeywordIndex& index, const QString& prefix, int minimum, int limit)
{
    auto keys = counts.keys();
    if (minimum > 1) keys.removeIf([&](const QString& key) { return counts.constFind(key)->positions.size() < minimum; });
    const auto compare = [&](const QString& a, const QString& b) {
        const int l = counts.constFind(a)->total(), r = counts.constFind(b)->total();
        return l == r ? a < b : l > r;
    };
    const auto n = limit < 0 ? keys.size() : std::min<qsizetype>(keys.size(), limit);
    std::partial_sort(keys.begin(), keys.begin() + n, keys.end(), compare);
    QVariantList result;
    for (int i = 0; i < n; ++i) {
        const auto& key = keys[i];
        const auto& value = *counts.constFind(key);
        const auto lookup = prefix + key;
        result.append(value.row(key, lookup));
        index.positions.insert(lookup, value.positions);
    }
    return result;
}

QVariantMap WordRank::row(int rank) const
{
    return {{"label", label}, {"lookup", "word:" + label}, {"rank", rank}, {"me", me},
            {"peer", peer}, {"unknown", unknown}, {"total", total()}};
}

QVariantMap KeywordIndex::wordPage(QString query, int page) const
{
    constexpr int size = 30;
    query = query.trimmed().toCaseFolded();
    const int count = int(ranking.size());
    const int pages = std::max(1, (count + size - 1) / size);
    page = std::clamp(page, 0, pages - 1);
    QVariantList rows;
    if (!query.isEmpty()) {
        const int rank = rankByWord.value(query);
        if (rank) rows.append(ranking.at(rank - 1).row(rank));
    } else {
        for (int i = page * size; i < std::min(count, (page + 1) * size); ++i)
            rows.append(ranking.at(i).row(i + 1));
    }
    return {{"rows", rows}, {"page", page}, {"pages", pages}, {"count", count}};
}

namespace {
// Both the index and literal search use the same dates, message kinds, URL removal
// and reply body. Only the statistical index collapses repeated responses.
template<class Visit>
void visitText(const core::chat_history& archive, const QString& conversation, int range, QDate today,
    const std::atomic_bool& canceled, Visit visit)
{
    static const QRegularExpression url(QStringLiteral(R"((?:https?://|www\.)\S+)"), QRegularExpression::CaseInsensitiveOption);
    const auto [start, end] = analysisRange(range, today);
    archive.visit_activity(conversation.toStdString(), true, [&](std::size_t position, const auto& message) {
        if (canceled.load()) return false;
        if (message.create_time_ms <= 0) return true;
        QString text;
        if (message.local_type == 1 && message.kind == core::chat_message_kind::text)
            text = QString::fromStdString(message.content);
        else if (message.app && message.app->kind == core::chat_message_app_kind::reference)
            text = QString::fromStdString(message.app->title);
        if (!text.isEmpty()) {
            const auto mine = message.direction_known ? std::optional(message.is_outgoing) : std::nullopt;
            visit(renderInlineEmoji(text).replace(url, " "), int(position), mine);
        }
        return !canceled.load();
    }, start.startOfDay().toMSecsSinceEpoch(), end.addDays(1).startOfDay().toMSecsSinceEpoch());
}
} // namespace

TextMatches searchKeywordText(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const QString& query, const std::atomic_bool& canceled)
{
    if (query.isEmpty() || canceled.load()) return {};
    Frequency count;
    visitText(archive, conversation, range, today, canceled, [&](const QString& text, int pos, std::optional<bool> mine) {
        qsizetype at = 0;
        while (!canceled.load() && (at = text.indexOf(query, at, Qt::CaseInsensitive)) >= 0) {
            count.record(mine, pos);
            at += query.size();
        }
    });
    if (canceled.load() || !count.total()) return {};
    return {count.row(query, "literal:" + query), std::move(count.positions)};
}

KeywordIndex indexKeywords(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const std::atomic_bool& canceled)
{
    static const QRegularExpression emoji(QStringLiteral(R"([\p{Extended_Pictographic}\p{Regional_Indicator}]|\x{20E3})"));
    if (canceled.load()) return {};
    ChatTerms terms(canceled);
    ChatPeople people(archive, conversation, canceled);
    Counts symbols, phrases, places;
    static const QRegularExpression place(QStringLiteral(
        R"((?:^|[在到去从回往]|[\s，。！？、])([^\P{Han}在到去从回往的了和一起]{1,8}?(?:火车站|地铁站|机场|公园|广场|大厦|大街|大道|小区|医院|大学|中学|小学|地铁口|车站|酒店|餐厅|景区|博物馆|图书馆|市|区|县|镇|村|路))|北京|上海|广州|深圳|杭州|成都|重庆|西安|南京|武汉|苏州|天津|长沙|郑州|青岛|厦门|宁波|合肥|福州|昆明|香港|澳门|台北)"));
    static const QRegularExpression trimEdges(QStringLiteral(R"(^[\p{P}\s]+|[\p{P}\s]+$)"));
    visitText(archive, conversation, range, today, canceled, [&](QString text, int position, std::optional<bool> mine) {
        text = normalizeResponses(std::move(text));
        if (text.size() <= 32 && !text.contains(emoji)) {
            const auto phrase = text.simplified().remove(trimEdges).toCaseFolded();
            if (phrase.size() >= 2 && phrase.size() <= 12 && phrase.front().isLetter()) {
                phrases[phrase].record(mine, position);
            }
        }
        people.mentions(text, position, mine);
        auto locations = place.globalMatch(text);
        while (locations.hasNext()) {
            const auto m = locations.next();
            places[m.captured(m.hasCaptured(1) ? 1 : 0)].record(mine, position);
        }
        terms.add(text, position, mine, people);
        if (text.contains(emoji)) {
            QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, text);
            int begin = 0;
            for (int at = finder.toNextBoundary(); at >= 0; at = finder.toNextBoundary()) {
                const auto part = text.mid(begin, at - begin);
                if (part.contains(emoji)) symbols[part].record(mine, position);
                begin = at;
            }
        }
    });
    KeywordIndex index;
    if (!canceled.load()) {
        terms.finish(index);
        if (canceled.load()) return {};
        people.finish(index);
        index.emoji = ranked(symbols, index, "emoji:");
        index.phrases = ranked(phrases, index, "phrase:", 2);
        index.people = ranked(people.counts, index, "person:");
        index.places = ranked(places, index, "place:");
    }
    return index;
}

} // namespace ksana::ui
