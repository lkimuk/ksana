#include "service/ChatTokenizer.h"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QTemporaryFile>
#include <QTextBoundaryFinder>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#ifdef Q_OS_WIN
#include <icu.h>
#endif
#ifdef KSANA_WITH_CPPJIEBA
#include <cppjieba/MixSegment.hpp>
#endif

namespace ksana::ui {
namespace {
QHash<QChar, QStringList> loadList(const QString& name)
{
    QFile file(":/chat/" + name);
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Missing chat lexicon");
    QHash<QChar, QStringList> entries;
    while (!file.atEnd()) {
        const auto entry = QString::fromUtf8(file.readLine()).trimmed();
        if (!entry.isEmpty()) entries[entry.front()].append(entry);
    }
    for (auto& group : entries) {
        std::sort(group.begin(), group.end(), [](const auto& l, const auto& r) { return l.size() > r.size(); });
    }
    return entries;
}

// The shared segmenter is immutable. In particular, never insert a word learned
// from one account into the process-wide dictionary.
struct Lexicon {
    QHash<QChar, QStringList> byInitial;
#ifdef KSANA_WITH_CPPJIEBA
    std::unique_ptr<cppjieba::DictTrie> dictionary;
    std::unique_ptr<cppjieba::HMMModel> hmm;
    std::unique_ptr<cppjieba::MixSegment> segmenter;
#endif
    Lexicon() : byInitial(loadList("chat-words.txt")) {
#ifdef KSANA_WITH_CPPJIEBA
        // MixSegment loads its files eagerly and expects native UTF-8 paths.
        // Only the two public model files leave qrc, never any chat data.
        std::unique_ptr<QTemporaryFile> dict(QTemporaryFile::createNativeFile(QStringLiteral(":/chat/dict/jieba.dict.utf8")));
        std::unique_ptr<QTemporaryFile> model(QTemporaryFile::createNativeFile(QStringLiteral(":/chat/dict/hmm_model.utf8")));
        if (dict && model && dict->size() == QFile(QStringLiteral(":/chat/dict/jieba.dict.utf8")).size()
            && model->size() == QFile(QStringLiteral(":/chat/dict/hmm_model.utf8")).size()
            && dict->size() > 0 && model->size() > 0) {
            dict->close();
            model->close();
            dictionary = std::make_unique<cppjieba::DictTrie>(dict->fileName().toStdString());
            hmm = std::make_unique<cppjieba::HMMModel>(model->fileName().toStdString());
            // Add only missing vocabulary to the DAG. Cutting at every match
            // would incorrectly split existing longer words such as 咖啡馆.
            for (const auto& group : std::as_const(byInitial)) {
                for (const auto& word : group) {
                    const auto utf8 = word.toStdString();
                    if (!dictionary->Find(utf8)) dictionary->InsertUserWord(utf8, 1000);
                }
            }
            segmenter = std::make_unique<cppjieba::MixSegment>(dictionary.get(), hmm.get());
        }
#endif
    }

    void cut(QStringView part, QStringList& out) const {
        if (part.isEmpty()) return;
        if (part.size() == 1) { out.append(part.toString()); return; }
#ifdef KSANA_WITH_CPPJIEBA
        if (segmenter) {
            std::vector<std::string> tokens;
            segmenter->Cut(part.toString().toStdString(), tokens, true);
            for (const auto& token : tokens) out.append(QString::fromStdString(token));
            return;
        }
#endif
#ifdef Q_OS_WIN
        UErrorCode status = U_ZERO_ERROR;
        using Iterator = std::unique_ptr<UBreakIterator, decltype(&ubrk_close)>;
        thread_local Iterator iterator(ubrk_open(UBRK_WORD, "zh_CN", nullptr, 0, &status), &ubrk_close);
        if (iterator) {
            ubrk_setText(iterator.get(), reinterpret_cast<const UChar*>(part.data()), int(part.size()), &status);
            if (U_SUCCESS(status)) {
                int start = ubrk_first(iterator.get());
                for (int end = ubrk_next(iterator.get()); end != UBRK_DONE; end = ubrk_next(iterator.get())) {
                    out.append(part.sliced(start, end - start).toString());
                    start = end;
                }
                return;
            }
        }
#endif
        QTextBoundaryFinder finder(QTextBoundaryFinder::Word, part.toString());
        qsizetype begin = 0;
        for (auto end = finder.toNextBoundary(); end >= 0; end = finder.toNextBoundary()) {
            out.append(part.sliced(begin, end - begin).toString());
            begin = end;
        }
    }
};

const Lexicon& sharedLexicon()
{
    static const Lexicon lexicon;
    return lexicon;
}
} // namespace

const QSet<QString>& stopWords()
{
    static const QSet<QString> words{
        "这个", "那个", "一个", "我们", "你们", "他们", "自己", "就是", "已经", "还是", "然后", "什么", "怎么",
        "这样", "没有", "不是", "可以", "一下", "现在", "如果", "因为", "所以", "时候", "真的", "知道", "觉得",
        "但是", "还有", "这些", "那么", "那里", "一个人", "我在", "我想", "我要", "有点", "一起去", "到了", "想去",
        "the", "an", "of", "and", "to", "it", "is", "in", "on", "you", "that", "this", "for", "my", "are", "with", "we"};
    return words;
}

const QSet<QString>& conversationalWords()
{
    static const QSet<QString> words{
        "哈哈", "嘿嘿", "呵呵", "嘻嘻", "呜呜", "嗯嗯", "啊啊", "哦哦", "哇哇", "呀呀", "好的", "好呀", "好哒",
        "好好好", "收到", "明白", "谢谢", "没事", "好吧", "好啦", "好啊", "是的", "对啊", "感觉", "好像", "这么",
        "今天", "明天", "昨天", "一起", "刚刚", "可能", "应该", "那个", "确实", "哈哈哈", "宝宝", "宝贝", "晚安", "早安",
        "不知道", "好耶", "贴贴", "绝绝子", "破防", "无语", "笑死", "为什么", "想要", "希望"};
    return words;
}

bool isEverydayWord(QStringView word)
{
    const auto text = word.toString();
    return stopWords().contains(text) || conversationalWords().contains(text);
}

QString wordTag(const QString& token)
{
#ifdef KSANA_WITH_CPPJIEBA
    const auto& lexer = sharedLexicon();
    return lexer.segmenter ? QString::fromStdString(lexer.segmenter->LookupTag(token.toStdString())) : QString();
#else
    Q_UNUSED(token);
    return {};
#endif
}

bool hasPersonTag(const QString& token)
{
    return wordTag(token).startsWith(QStringLiteral("nr"));
}

QVector<ExpressionMatch> chatExpressions(QStringView clause)
{
    static const auto byInitial = [] {
        QHash<QChar, QVector<ExpressionMatch>> groups;
        QFile file(":/chat/chat-expressions.txt");
        if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Missing expression lexicon");
        while (!file.atEnd()) {
            auto line = QString::fromUtf8(file.readLine()).simplified().split(' ', Qt::SkipEmptyParts);
            if (line.isEmpty()) continue;
            const auto category = line.takeFirst();
            for (const auto& word : line) groups[word.front()].append({0, word, category});
        }
        for (auto& group : groups)
            std::sort(group.begin(), group.end(), [](const auto& a, const auto& b) { return a.text.size() > b.text.size(); });
        return groups;
    }();
    QVector<ExpressionMatch> result;
    for (qsizetype i = 0; i < clause.size(); ++i) {
        const auto it = byInitial.constFind(clause[i]);
        if (it == byInitial.cend()) continue;
        for (const auto& entry : *it) {
            if (!clause.sliced(i).startsWith(entry.text)) continue;
            const auto end = i + entry.text.size();
            // Count the longest literal once. Don't classify plural or negated addresses as affection.
            const auto before = clause.first(i);
            const bool negated = before.endsWith(u"不") || before.endsWith(u"没") || before.endsWith(u"不再") || before.endsWith(u"别");
            const bool plural = entry.text.endsWith(u'你') && end < clause.size() && clause[end] == u'们';
            if (!plural && !negated) result.append({i, entry.text, entry.category});
            i = end - 1;
            break;
        }
    }
    return result;
}

QString normalizeResponses(QString text)
{
    // A narrow allowlist keeps meaningful reduplication and repeated nouns intact.
    static const QRegularExpression sounds(QStringLiteral(R"(([哈嘻嘿呵呜啊嗯哦哇呀])\1{2,})"));
    static const QRegularExpression replies(QStringLiteral(R"((收到|好的|好哒|好呀|晚安|谢谢|可以|明白|知道了)(?:\1)+)"));
    static const QRegularExpression yes(QStringLiteral("好{4,}"));
    return text.replace(sounds, "\\1\\1").replace(replies, "\\1").replace(yes, "好好好");
}

// Detect stock phrases on the original clause, not the token stream: the HMM
// may attach a verb to its neighbour (e.g. 去看 / 电影). Keep word boundaries
// unchanged and choose the longest phrase at each starting position.
QStringList chatPhrases(QStringView clause)
{
    static const auto byInitial = loadList("chat-phrases.txt");
    QStringList matches;
    for (qsizetype i = 0; i < clause.size(); ++i) {
        const auto found = byInitial.constFind(clause[i]);
        if (found == byInitial.cend()) continue;
        for (const auto& phrase : *found) {
            if (!clause.sliced(i).startsWith(phrase)) continue;
            matches.append(phrase);
            i += phrase.size() - 1;
            break;
        }
    }
    return matches;
}

QStringList segmentHan(QStringView clause, const std::atomic_bool& canceled)
{
    if (canceled.load() || clause.isEmpty()) return {};
    const auto& lexicon = sharedLexicon();
    QStringList result;
#ifdef KSANA_WITH_CPPJIEBA
    if (lexicon.segmenter) {
        // Bound the Viterbi workspace for unpunctuated pasted text.
        while (!clause.isEmpty()) {
            if (canceled.load()) return {};
            auto n = std::min<qsizetype>(clause.size(), 2048);
            if (n < clause.size() && clause[n].isLowSurrogate()) --n;
            lexicon.cut(clause.first(n), result);
            clause = clause.sliced(n);
        }
        return result;
    }
#endif
    qsizetype start = 0;
    for (qsizetype i = 0; i < clause.size();) {
        if (canceled.load()) return {};
        const auto it = lexicon.byInitial.constFind(clause[i]);
        const auto before = i;
        if (it != lexicon.byInitial.cend()) {
            for (const auto& word : *it) {
                if (!clause.sliced(i).startsWith(word)) continue;
                lexicon.cut(clause.sliced(start, i - start), result);
                result.append(word);
                i += word.size();
                start = i;
                break;
            }
        }
        if (i == before) ++i;
    }
    lexicon.cut(clause.sliced(start), result);
    return result;
}

} // namespace ksana::ui
