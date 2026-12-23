#include "service/ChatTerms.h"
#include "service/ChatTokenizer.h"
#include "service/ChatPeople.h"

#include <QRegularExpression>
#include <QSet>
#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <numeric>

namespace ksana::ui {
namespace {
const QSet<QString> stop{
    "这个", "那个", "一个", "我们", "你们", "他们", "自己", "就是", "已经", "还是", "然后", "什么", "怎么",
    "这样", "没有", "不是", "可以", "一下", "现在", "如果", "因为", "所以", "时候", "真的", "知道", "觉得",
    "但是", "还有", "这些", "那么", "那里", "一个人", "我在", "我想", "我要", "有点", "一起去", "到了", "想去",
    "the", "an", "of", "and", "to", "it", "is", "in", "on", "you", "that", "this", "for", "my", "are", "with", "we"};
const QSet<QString> conversational{
    "哈哈", "嘿嘿", "呵呵", "嘻嘻", "呜呜", "嗯嗯", "啊啊", "哦哦", "哇哇", "呀呀", "好的", "好呀", "好哒",
    "好好好", "收到", "明白", "谢谢", "没事", "好吧", "好啦", "好啊", "是的", "对啊", "感觉", "好像", "这么",
    "今天", "明天", "昨天", "一起", "刚刚", "可能", "应该", "那个", "确实", "哈哈哈", "宝宝", "宝贝", "晚安", "早安"};

struct Token {
    QString text;
    int count = 0;
    bool han = false;
    bool word = false;
    bool topic = false;
};
struct Message {
    int position;
    std::optional<bool> mine;
    qsizetype begin, end;
};

// A candidate never crosses a punctuation, whitespace or message boundary.
// Only repeated sequences need context histograms. Compute them one at a time
// on the sorted sequence offsets, rather than storing every substring.
struct Gram {
    std::array<int, 5> ids{-1, -1, -1, -1, -1};
    auto operator<=>(const Gram&) const = default;
    friend size_t qHash(const Gram& gram, size_t seed = 0) noexcept {
        return qHashRange(gram.ids.begin(), gram.ids.end(), seed);
    }
};
struct Context {
    QHash<int, int> counts;
    double entropy(int n) const {
        double value = 0;
        for (int count : counts) {
            const double p = double(count) / n;
            value -= p * std::log2(p);
        }
        return value;
    }
};

bool lowInformation(const QString& phrase)
{
    static const QString starts = "我你他她它是在有这那就也都的了把还不和与给想很又要去到从再说让";
    static const QString ends = "的了吗吧啊呢呀是在和就也都我你他她它很想要去又给";
    return starts.contains(phrase.front()) || ends.contains(phrase.back());
}

// Keep phrase discovery independent of the process-wide dictionary. A common
// two-token name may become a word here; stock sentences never become words.
struct Discovery {
    QHash<Gram, QString> phrases;
    QSet<Gram> compounds;
};

QVariantList topics(const Counts& candidates, const QVector<QVector<int>>& documents,
    const QStringList& labels, KeywordIndex& index, const std::atomic_bool& canceled)
{
    if (labels.isEmpty()) return {};
    // Only the best-supported terms enter the graph. Repeated words in one
    // message still count in the frequency list but cannot dominate the graph.
    constexpr int limit = 1024;
    QVector<int> ids(labels.size());
    std::iota(ids.begin(), ids.end(), 0);
    const auto support = [&](int i) { return candidates.constFind(labels.at(i))->positions.size(); };
    const auto better = [&](int a, int b) {
        return support(a) == support(b) ? labels.at(a) < labels.at(b) : support(a) > support(b);
    };
    const int n = std::min(limit, int(ids.size()));
    std::partial_sort(ids.begin(), ids.begin() + n, ids.end(), better);
    QVector<int> node(labels.size(), -1);
    for (int i = 0; i < n; ++i) node[ids.at(i)] = i;
    QVector<QHash<int, int>> graph(n);
    QVector<int> degree(n);
    for (const auto& doc : documents) {
        if (canceled.load()) return {};
        for (qsizetype i = 0; i < doc.size(); ++i) {
            const int a = node.at(doc[i]);
            if (a < 0) continue;
            for (auto j = i + 1; j < doc.size() && j <= i + 4; ++j) {
                const int b = node.at(doc[j]);
                if (b < 0 || a == b) continue;
                ++graph[a][b]; ++graph[b][a]; ++degree[a]; ++degree[b];
            }
        }
    }
    QVector<double> rank(n, 1.0);
    for (int pass = 0; pass < 16; ++pass) {
        if (canceled.load()) return {};
        QVector<double> next(n, 0.15);
        for (int i = 0; i < n; ++i) {
            if (!degree.at(i)) { next[i] = 1.0; continue; }
            const auto& edges = graph.at(i);
            for (auto it = edges.cbegin(); it != edges.cend(); ++it)
                next[it.key()] += 0.85 * rank.at(i) * it.value() / degree.at(i);
        }
        rank.swap(next);
    }
    QVector<double> scores(n);
    for (int i = 0; i < n; ++i) {
        const auto& label = labels.at(ids.at(i));
        const auto& frequency = *candidates.constFind(label);
        const double df = frequency.positions.size();
        const double tf = std::min(double(frequency.total()), df * 1.5);
        const double idf = 1 + std::log((1 + double(documents.size())) / (1 + df));
        const double specificity = 1 + 0.08 * std::clamp(int(label.size()) - 2, 0, 4);
        scores[i] = tf * idf * specificity * (1 + 0.45 * std::log1p(rank.at(i)));
    }
    ids.resize(n);
    std::sort(ids.begin(), ids.end(), [&](int a, int b) {
        const double diff = scores.at(node.at(a)) - scores.at(node.at(b));
        return diff == 0 ? better(a, b) : diff > 0;
    });
    QVariantList result;
    for (int id : ids) {
        const auto& label = labels.at(id);
        const auto& value = *candidates.constFind(label);
        // Avoid showing both a phrase and its constituent for identical hits.
        const bool redundant = std::any_of(result.cbegin(), result.cend(), [&](const QVariant& item) {
            const auto other = item.toMap().value("label").toString();
            return (other.contains(label) || label.contains(other)) && candidates.constFind(other)->positions == value.positions;
        });
        if (redundant) continue;
        const auto key = "topic:" + label;
        result.append(value.row(label, key));
        index.positions.insert(key, value.positions);
        if (result.size() == 30) break;
    }
    return result;
}
} // namespace

struct ChatTerms::Data {
    const std::atomic_bool& canceled;
    QVector<Token> vocabulary;
    QHash<QString, int> ids;
    QVector<int> stream;
    QVector<Message> messages;
    QHash<quint64, int> pairs;
    Counts stock, groups;
    QHash<QString, Counts> variants;
    QSet<QString> expressions;
    int hanCount = 0;

    explicit Data(const std::atomic_bool& cancel) : canceled(cancel) {}
    static quint64 pair(int a, int b) { return (quint64(a) << 32) | quint32(b); }
    void append(const QString& word, bool han) {
        int id = ids.value(word, -1);
        if (id < 0) {
            id = int(vocabulary.size());
            ids.insert(word, id);
            const bool keep = word.size() >= 2 && word.size() <= 30 && word.front().isLetter() && !stop.contains(word);
            vocabulary.append({word, 0, han, keep, keep && !conversational.contains(word)});
        }
        ++vocabulary[id].count;
        if (han) {
            ++hanCount;
            if (!stream.isEmpty() && stream.constLast() >= 0) ++pairs[pair(stream.constLast(), id)];
        }
        stream.append(id);
    }

    Discovery discover() const {
        Discovery result;
        if (messages.size() < 2) return result;
        // Sort a single length at a time. Requiring every adjacent pair to recur
        // prunes most unique text before allocating any candidate strings.
        struct Offset { qsizetype start; int doc; };
        for (int size = 2; size <= 5; ++size) {
            QVector<Offset> offsets;
            int doc = 0;
            for (const auto& msg : messages) {
                if (canceled.load()) return {};
                int run = 0;
                for (auto i = msg.begin; i < msg.end; ++i) {
                    const int id = stream[i];
                    if (id < 0 || !vocabulary[id].han) { run = 0; continue; }
                    run = run && pairs.value(pair(stream[i - 1], id)) >= 2 ? run + 1 : 1;
                    if (run >= size) offsets.append({i - size + 1, doc});
                }
                ++doc;
            }
            if (offsets.isEmpty()) break;
            auto key = [&](const Offset& at) {
                Gram gram;
                std::copy_n(stream.constData() + at.start, size, gram.ids.begin());
                return gram;
            };
            std::sort(offsets.begin(), offsets.end(), [&](const Offset& a, const Offset& b) {
                const auto l = key(a), r = key(b);
                return l == r ? a.start < b.start : l < r;
            });
            for (qsizetype i = 0, end; i < offsets.size(); i = end) {
                if (canceled.load()) return {};
                const auto gram = key(offsets.at(i));
                end = i + 1;
                while (end < offsets.size() && key(offsets.at(end)) == gram) ++end;
                if (offsets.at(i).doc == offsets.at(end - 1).doc) continue;
                QString phrase;
                double pmi = 100;
                bool substantive = false;
                for (int j = 0; j < size; ++j) {
                    const auto& token = vocabulary[gram.ids[j]];
                    phrase += token.text;
                    substantive |= token.topic;
                    if (j) {
                        const double joint = pairs.value(pair(gram.ids[j - 1], gram.ids[j]));
                        pmi = std::min(pmi, std::log2(joint * hanCount / (double(vocabulary[gram.ids[j - 1]].count) * token.count)));
                    }
                }
                if (phrase.size() > 12 || phrase.size() < 3) continue;
                if (stock.contains(phrase) || !substantive || lowInformation(phrase) || pmi < 1.0) continue;
                Context left, right;
                int support = 0, previous = -1;
                for (auto j = i; j < end; ++j) {
                    const auto& hit = offsets.at(j);
                    if (hit.doc == previous) continue;
                    previous = hit.doc;
                    ++support;
                    ++left.counts[hit.start ? stream[hit.start - 1] : -1];
                    ++right.counts[stream[hit.start + size]];
                }
                const double freedom = std::min(left.entropy(support), right.entropy(support));
                if (support >= 3 && freedom >= 0.5) result.phrases.insert(gram, phrase);
                if (size == 2 && support >= 3 && pmi >= 1.5 && freedom >= 0.65
                    && !expressions.contains(vocabulary[gram.ids[0]].text) && !expressions.contains(vocabulary[gram.ids[1]].text)
                    && vocabulary[gram.ids[0]].topic && vocabulary[gram.ids[1]].topic && phrase.size() <= 8)
                    result.compounds.insert(gram);
            }
        }
        return result;
    }
};

ChatTerms::ChatTerms(const std::atomic_bool& canceled) : data_(std::make_unique<Data>(canceled)) {}
ChatTerms::~ChatTerms() = default;

void ChatTerms::add(const QString& text, int position, std::optional<bool> mine, ChatPeople& people)
{
    static const QRegularExpression runs(QStringLiteral(R"((\p{Han}+)|(?:(?!\p{Han})\p{L})(?:(?!\p{Han})[\p{L}\p{M}\p{N}])*)"));
    auto& data = *data_;
    const auto begin = data.stream.size();
    auto parts = runs.globalMatch(text);
    while (parts.hasNext()) {
        if (data.canceled.load()) return;
        const auto match = parts.next();
        if (match.hasCaptured(1)) {
            const auto clause = match.capturedView();
            for (const auto& phrase : chatPhrases(clause)) data.stock[phrase].record(mine, position);
            QStringList tokens;
            qsizetype start = 0;
            for (const auto& hit : chatExpressions(clause)) {
                data.groups[hit.category].record(mine, position);
                data.variants[hit.category][hit.text].record(mine, position);
                data.stock[hit.text].record(mine, position);
                // Keep variants distinct, even if the DAG would split them into single characters.
                // Longer advice like 路上注意安全 belongs to phrases; retain its ordinary words.
                if (hit.category == "关心") continue;
                tokens += segmentHan(clause.sliced(start, hit.start - start), data.canceled);
                data.expressions.insert(hit.text);
                tokens.append(hit.text);
                start = hit.start + hit.text.size();
            }
            tokens += segmentHan(clause.sliced(start), data.canceled);
            if (!people.mentioned(match.capturedStart())) people.add(clause, tokens, position, mine);
            for (const auto& token : tokens) data.append(token, true);
        } else if (match.capturedLength() <= 30) {
            data.append(match.captured().toCaseFolded(), false);
        }
        data.stream.append(-1);
    }
    if (begin != data.stream.size()) data.messages.append({position, mine, begin, data.stream.size()});
}

void ChatTerms::finish(KeywordIndex& index)
{
    const auto& data = *data_;
    if (data.canceled.load()) return;
    const auto learned = data.discover();
    if (data.canceled.load()) return;
    Counts words, candidates;
    Counts phrases = data.stock;
    QHash<QString, int> ids;
    QStringList labels;
    QVector<QVector<int>> documents;
    documents.reserve(data.messages.size());
    for (const auto& msg : data.messages) {
        if (data.canceled.load()) return;
        auto& doc = documents.emplaceBack();
        const auto topic = [&](const QString& term) {
            int id = ids.value(term, -1);
            if (id < 0) {
                id = int(labels.size());
                labels.append(term);
                ids.insert(term, id);
            }
            auto& count = candidates[term];
            if (count.positions.isEmpty() || count.positions.constLast() != msg.position) doc.append(id);
            count.record(msg.mine, msg.position);
        };
        for (auto i = msg.begin; i < msg.end; ++i) {
            const int id = data.stream[i];
            if (id < 0) continue;
            const auto& token = data.vocabulary[id];
            Gram gram;
            QString longest;
            bool compound = false;
            if (token.han) {
                for (int j = 0; j < 5 && i + j < msg.end && data.stream[i + j] >= 0; ++j) {
                    gram.ids[j] = data.stream[i + j];
                    if (!j) continue;
                    if (j == 1) compound = learned.compounds.contains(gram);
                    const auto found = learned.phrases.constFind(gram);
                    if (found != learned.phrases.cend()) longest = *found;
                }
            }
            if (!longest.isEmpty()) {
                phrases[longest].record(msg.mine, msg.position);
                if (!lowInformation(longest)) topic(longest);
            }
            if (compound) {
                const auto merged = token.text + data.vocabulary[data.stream[++i]].text;
                words[merged].record(msg.mine, msg.position);
                if (merged != longest) topic(merged);
            } else if (token.word) {
                words[token.text].record(msg.mine, msg.position);
                if (token.topic) topic(token.text);
            }
        }
    }
    // Link a recurring stock expression to each of its source messages even
    // if its literal spelling was segmented differently across contexts.
    auto stockLabels = data.stock.keys();
    std::sort(stockLabels.begin(), stockLabels.end());
    for (const auto& label : stockLabels) {
        const auto& hits = *data.stock.constFind(label);
        if (hits.positions.size() < 2 || lowInformation(label) || candidates.contains(label)) continue;
        qsizetype cursor = 0;
        const int id = int(labels.size());
        labels.append(label);
        candidates.insert(label, hits);
        for (int pos : hits.positions) {
            while (cursor < data.messages.size() && data.messages[cursor].position < pos) ++cursor;
            if (cursor < documents.size()) documents[cursor].append(id);
        }
    }
    index.ranking.reserve(words.size());
    for (auto it = words.cbegin(); it != words.cend(); ++it) {
        if (data.canceled.load()) return;
        index.ranking.append({it.key(), it->me, it->peer, it->unknown});
        index.positions.insert("word:" + it.key(), it->positions);
    }
    std::sort(index.ranking.begin(), index.ranking.end(), [](const WordRank& a, const WordRank& b) {
        return a.total() == b.total() ? a.label < b.label : a.total() > b.total();
    });
    for (int i = 0; i < index.ranking.size(); ++i) index.rankByWord.insert(index.ranking.at(i).label, i + 1);
    index.words = index.wordPage({}, 0).value("rows").toList();
    index.expressions = ranked(data.groups, index, "group:");
    for (auto& item : index.expressions) {
        auto group = item.toMap();
        const auto name = group.value("label").toString();
        group.insert("variants", ranked(*data.variants.constFind(name), index, "variant:", 1, -1));
        item = group;
    }
    index.collocations = ranked(phrases, index, "collocation:", 2);
    index.topics = topics(candidates, documents, labels, index, data.canceled);
}

} // namespace ksana::ui
