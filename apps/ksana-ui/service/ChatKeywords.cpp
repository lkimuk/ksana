#include "service/ChatKeywords.h"
#include "service/ChatEmoticons.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QSet>
#include <QTextBoundaryFinder>
#include <algorithm>
#include <memory>
#ifdef Q_OS_WIN
#include <icu.h>
#endif

namespace ksana::ui {
namespace {

struct Frequency {
    int me = 0, peer = 0, unknown = 0;
    QVector<int> positions;
    int total() const { return me + peer + unknown; }
    void record(const core::chat_message& message, int position) {
        if (!message.direction_known) ++unknown;
        else ++(message.is_outgoing ? me : peer);
        if (positions.isEmpty() || positions.last() != position) positions.append(position);
    }
};
using Counts = QHash<QString, Frequency>;

QVariantList ranked(const Counts& counts, KeywordIndex& index, const QString& prefix, int minimum = 1)
{
    auto keys = counts.keys();
    const auto compare = [&](const QString& a, const QString& b) {
        const int l = counts.constFind(a)->total(), r = counts.constFind(b)->total();
        return l == r ? a < b : l > r;
    };
    const auto n = std::min<qsizetype>(keys.size(), 30);
    std::partial_sort(keys.begin(), keys.begin() + n, keys.end(), compare);
    QVariantList result;
    for (int i = 0; i < n; ++i) {
        const auto& key = keys[i];
        const auto& value = *counts.constFind(key);
        if (value.total() < minimum) break;
        const auto lookup = prefix + key;
        result.append(QVariantMap{{"label", key}, {"lookup", lookup}, {"me", value.me},
            {"peer", value.peer}, {"unknown", value.unknown}, {"total", value.total()}});
        index.positions.insert(lookup, value.positions);
    }
    return result;
}

class Segmenter {
#ifdef Q_OS_WIN
    UErrorCode status_ = U_ZERO_ERROR;
    std::unique_ptr<UBreakIterator, decltype(&ubrk_close)> iterator_{
        ubrk_open(UBRK_WORD, "zh_CN", nullptr, 0, &status_), &ubrk_close};
#endif
public:
    template<typename Handler>
    void words(const QString& text, Handler record) {
#ifdef Q_OS_WIN
        if (iterator_) {
            UErrorCode code = U_ZERO_ERROR;
            ubrk_setText(iterator_.get(), reinterpret_cast<const UChar*>(text.utf16()), int(text.size()), &code);
            if (U_SUCCESS(code)) {
                int start = ubrk_first(iterator_.get());
                for (int end = ubrk_next(iterator_.get()); end != UBRK_DONE; end = ubrk_next(iterator_.get())) {
                    if (ubrk_getRuleStatus(iterator_.get()) >= UBRK_WORD_LETTER) record(text.mid(start, end - start));
                    start = end;
                }
                return;
            }
        }
#endif
        static const QRegularExpression token(QStringLiteral(R"(\p{Han}{2,}|[\p{L}\p{M}]{2,})"));
        auto matches = token.globalMatch(text);
        while (matches.hasNext()) record(matches.next().captured());
    }
};

} // namespace

KeywordIndex indexKeywords(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const std::atomic_bool& canceled)
{
    static const QSet<QString> stop{"这个", "那个", "一个", "我们", "你们", "他们", "自己", "就是", "已经",
        "还是", "然后", "什么", "怎么", "这样", "没有", "不是", "可以", "一下", "现在", "如果", "因为", "所以",
        "时候", "真的", "知道", "觉得", "但是", "还有", "这些", "那么", "那里", "一个人", "the", "an", "of",
        "and", "to", "it", "is", "in", "on", "you", "that", "this", "for", "my", "are", "with", "we"};
    static const QRegularExpression url(QStringLiteral(R"((?:https?://|www\.)\S+)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression emoji(QStringLiteral(R"([\p{Extended_Pictographic}\p{Regional_Indicator}]|\x{20E3})"));
    const auto [start, end] = analysisRange(range, today);
    const auto from = start.startOfDay().toMSecsSinceEpoch();
    const auto until = end.addDays(1).startOfDay().toMSecsSinceEpoch();
    Segmenter segmenter;
    Counts words, symbols, phrases, people, places;
    // These are explicit mentions and address-like phrases, not inferred identities.
    static const QString surnames = QStringLiteral(
        "王李张刘陈杨黄赵吴周徐孙马朱胡郭何林高罗郑梁谢宋唐许韩冯邓曹彭曾萧肖田董潘袁蔡余杜叶程苏魏吕丁任沈姚卢姜崔"
        "钟陆汪范金石廖贾夏韦傅方白邹孟熊秦邱江尹薛闫段雷侯龙史陶黎贺顾毛郝龚邵万钱严赖武戴莫孔向汤");
    static const QRegularExpression person(QStringLiteral(
        R"((?:(?<![\p{L}\p{N}_.+%-])[@＠]([\p{L}\p{N}_-]{2,16})(?=\s|$|\p{P})|([小老阿][%1安宁明华强伟杰雨婷静雪丽芳红青]|[%1](?:老师|医生|教授|先生|女士|同学|师傅|总|哥|姐))))")
        .arg(surnames));
    static const QRegularExpression place(QStringLiteral(
        R"((?:^|[在到去从回往]|[\s，。！？、])([^\P{Han}在到去从回往的了和一起]{1,8}?(?:火车站|地铁站|机场|公园|广场|大厦|大街|大道|小区|医院|大学|中学|小学|地铁口|车站|酒店|餐厅|景区|博物馆|图书馆|市|区|县|镇|村|路))|北京|上海|广州|深圳|杭州|成都|重庆|西安|南京|武汉|苏州|天津|长沙|郑州|青岛|厦门|宁波|合肥|福州|昆明|香港|澳门|台北)"));
    static const QRegularExpression trimEdges(QStringLiteral(R"(^[\p{P}\s]+|[\p{P}\s]+$)"));
    archive.visit_activity(conversation.toStdString(), true, [&](std::size_t position, const auto& message) {
        if (canceled.load()) return false;
        if (message.create_time_ms <= 0) return true;
        QString text;
        if (message.local_type == 1 && message.kind == core::chat_message_kind::text) {
            text = QString::fromStdString(message.content);
        } else if (message.app && message.app->kind == core::chat_message_app_kind::reference) {
            text = QString::fromStdString(message.app->title);
        }
        if (text.isEmpty()) return true;
        text = renderInlineEmoji(text).replace(url, " ");
        if (text.size() <= 32 && !text.contains(emoji)) {
            const auto phrase = text.simplified().remove(trimEdges).toCaseFolded();
            if (phrase.size() >= 2 && phrase.size() <= 12 && phrase.front().isLetter()) {
                phrases[phrase].record(message, int(position));
            }
        }
        auto names = person.globalMatch(text);
        while (names.hasNext()) {
            const auto m = names.next();
            people[m.captured(m.hasCaptured(1) ? 1 : 2)].record(message, int(position));
        }
        auto locations = place.globalMatch(text);
        while (locations.hasNext()) {
            const auto m = locations.next();
            places[m.captured(m.hasCaptured(1) ? 1 : 0)].record(message, int(position));
        }
        segmenter.words(text, [&](const QString& token) {
            if (token.size() < 2 || token.size() > 30 || !token.front().isLetter()) return;
            const auto key = token.toCaseFolded();
            if (!stop.contains(key)) words[key].record(message, int(position));
        });
        if (text.contains(emoji)) {
            QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, text);
            int begin = 0;
            for (int at = finder.toNextBoundary(); at >= 0; at = finder.toNextBoundary()) {
                const auto part = text.mid(begin, at - begin);
                if (part.contains(emoji)) symbols[part].record(message, int(position));
                begin = at;
            }
        }
        return true;
    }, from, until);
    KeywordIndex index;
    if (!canceled.load()) {
        index.words = ranked(words, index, "word:");
        index.emoji = ranked(symbols, index, "emoji:");
        index.phrases = ranked(phrases, index, "phrase:", 2);
        index.people = ranked(people, index, "person:");
        index.places = ranked(places, index, "place:");
    }
    return index;
}

} // namespace ksana::ui
