#include "service/ChatPeople.h"
#include "service/ChatTokenizer.h"
#include <QRegularExpression>
#include <algorithm>

namespace ksana::ui {
namespace {
const QString surnames = QStringLiteral(
    "王李张刘陈杨黄赵吴周徐孙马朱胡郭何林高罗郑梁谢宋唐许韩冯邓曹彭曾萧肖田董潘袁蔡余杜叶程苏魏吕丁任沈姚卢姜崔"
    "钟陆汪范金石廖贾夏韦傅方白邹孟熊秦邱江尹薛闫段雷侯龙史陶黎贺顾毛郝龚邵万钱严赖武戴莫孔向汤");
const QSet<QString> excluded{"所有人", "全体成员", "大家", "微信", "小程序", "小红书", "老毛病", "小黄车", "文件传输助手"};

bool hasNameCharacter(const QString& word)
{
    return std::any_of(word.cbegin(), word.cend(), [](QChar c) { return c.isLetterOrNumber(); });
}

// An ordinary dictionary word (verb, adjective, time word, pronoun, particle)
// is never a name candidate on its own. Unknown out-of-dictionary words and
// noun/nr entries remain eligible and are judged by context and corpus usage.
bool ordinaryWord(const QString& word)
{
    if (isEverydayWord(word)) return true;
    const auto tag = wordTag(word);
    if (tag.isEmpty() || tag == QStringLiteral("x") || tag.startsWith(QStringLiteral("nr"))
        || tag.startsWith(QStringLiteral("n"))) {
        return false;
    }
    return true;
}

bool plausibleName(const QString& name)
{
    return name.size() >= 2 && name.size() <= 24 && hasNameCharacter(name)
        && !excluded.contains(name);
}
}

ChatPeople::ChatPeople(const core::chat_history& archive, const QString& conversation, const std::atomic_bool& canceled)
{
    QSet<QString> names;
    auto remember = [&](const std::string& value, bool confirmed) {
        const auto name = QString::fromStdString(value).trimmed();
        if (plausibleName(name) && !name.startsWith("wxid_")) {
            names.insert(name);
            if (confirmed) confirmedNames_.insert(name);
        }
        return !canceled.load();
    };
    // Remarks are deliberately set by the account owner and are stronger
    // evidence than self-chosen nicknames.
    archive.visit_contact_names([&](const std::string& value, core::chat_contact_name_source source) {
        return remember(value, source == core::chat_contact_name_source::remark);
    });
    if (conversation.endsWith("@chatroom") && !canceled.load()) {
        for (const auto& member : archive.room_members(conversation.toStdString())) {
            if (!remember(member.room_display_name, false)) return;
            if (!remember(member.contact.remark, true)) return;
        }
    }
    for (const auto& name : names)
        aliases_[name.front()].append(name);
    for (auto& list : aliases_)
        std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.size() > b.size(); });
}

// A mention is counted once, not again as an inferred name in the same span.
void ChatPeople::mentions(const QString& text, int position, std::optional<bool> mine)
{
    mentions_.clear();
    static const QRegularExpression mention(QStringLiteral(
        R"((?<![\p{L}\p{N}_.+%-])[@＠]([\p{L}\p{N}_-]{2,24})(?=\s|\x{2005}|$|\p{P}))"));
    if (!text.contains('@') && !text.contains(u'＠')) return;
    auto matches = mention.globalMatch(text);
    while (matches.hasNext()) {
        const auto match = matches.next();
        const auto label = match.captured(1);
        if (!excluded.contains(label) && hasNameCharacter(label)) {
            counts[label].record(mine, position);
            explicitlyMentioned_.insert(label);
        }
        for (auto i = match.capturedStart(1); i < match.capturedEnd(1); ++i) mentions_.insert(i);
    }
}

void ChatPeople::add(QStringView clause, const QStringList& tokens, int position, std::optional<bool> mine)
{
    static const QRegularExpression title(QStringLiteral("^[%1](?:老师|医生|教授|先生|女士|同学|师傅|总|哥|姐)").arg(surnames));
    static const QRegularExpression prefix(QStringLiteral("(?:约了?|找了?|跟|联系|和|让|见到|碰到|问问?|告诉|叫|给|谢谢|请|喊|等|陪|通知|认识|看见|听说)$"));
    static const QRegularExpression suffix(QStringLiteral("^(?:说|问|告诉|来了|来找|去|到了|回了|回复|发来|打电话|同学|老师|一起|在吗|你好|约我|帮我|今天|明天|请客)"));
    static const QRegularExpression nonPerson(QStringLiteral("^(?:小红书|小程序|老毛病|小黄车|小黄鸭|小雨伞|小王子|小米手机|小白兔|小龙虾|小李飞刀)"));
    static const auto nicknameChars = surnames + "安宁明华强伟杰雨婷静雪丽芳红青";
    qsizetype offset = 0, consumed = 0;
    for (qsizetype i = 0; i < tokens.size(); ++i) {
        const auto& token = tokens[i];
        const auto start = offset;
        offset += token.size();
        if (start < consumed || start >= clause.size()) continue;
        const auto rest = clause.sliced(start);
        const auto first = rest.front();
        const bool nickname = rest.size() >= 2 && QStringView(u"小老阿").contains(first) && nicknameChars.contains(rest[1]);
        const bool surname = surnames.contains(first);
        const auto aliases = aliases_.constFind(first);
        if (!nickname && !surname && aliases == aliases_.cend()) continue;
        if (nonPerson.matchView(rest).hasMatch()) continue;
        const auto before = clause.sliced(std::max<qsizetype>(0, start - 4), std::min<qsizetype>(4, start));
        const bool addressed = prefix.matchView(before).hasMatch();
        auto context = [&](qsizetype size) { return addressed || suffix.matchView(rest.sliced(size)).hasMatch(); };
        auto boundary = [&](qsizetype size) {
            qsizetype length = 0;
            for (auto j = i; j < tokens.size() && length < size; ++j) length += tokens[j].size();
            return length == size;
        };
        QString name;
        if (surname) {
            const auto found = title.matchView(rest);
            if (found.hasMatch() && boundary(found.capturedLength())) {
                name = found.captured();
                ++strongMentions_[name];
            }
        }
        if (name.isEmpty() && aliases != aliases_.cend()) {
            for (const auto& alias : *aliases) {
                if (!rest.startsWith(alias) || !boundary(alias.size())) continue;
                const bool suffixHit = suffix.matchView(rest.sliced(alias.size())).hasMatch();
                const bool strong = addressed || suffixHit;
                // Dictionary/ordinary words need an explicit address
                // (找/约了/告诉…) or a standalone message; generic context
                // like 一起/今天 is not evidence.
                if (ordinaryWord(alias) && !addressed && clause != alias) continue;
                if (strong || clause == alias) {
                    name = alias;
                    if (strong) ++strongMentions_[name];
                    else ++weakMentions_[name];
                    break;
                }
            }
        }
        if (name.isEmpty() && nickname && boundary(2) && context(2)) {
            const auto candidate = rest.first(2).toString();
            if (!ordinaryWord(candidate)) {
                name = candidate;
                ++strongMentions_[name];
            }
        }
        if (name.isEmpty() && surname && token.size() >= 2 && token.size() <= 4 && !ordinaryWord(token)
            && context(token.size())) {
            auto it = personTags_.constFind(token);
            const bool person = it == personTags_.cend() ? hasPersonTag(token) : it.value();
            if (it == personTags_.cend()) personTags_.insert(token, person);
            if (person) {
                name = token;
                ++strongMentions_[name];
            }
        }
        if (name.isEmpty() || excluded.contains(name)) continue;
        if (name == "小雨" && !addressed) {
            static const QRegularExpression weather(QStringLiteral("(?:天气|预报|下|有|转|到|阵雨|阴|伴随|局部|零星)$"));
            if (weather.matchView(before).hasMatch() || !suffix.matchView(rest.sliced(2)).hasMatch()) continue;
        }
        counts[name].record(mine, position);
        consumed = start + name.size();
    }
}

void ChatPeople::finish(const KeywordIndex& index)
{
    for (auto it = counts.begin(); it != counts.end();) {
        const auto& name = it.key();
        const bool explicitMention = explicitlyMentioned_.contains(name);
        const int weak = weakMentions_.value(name, 0);
        const int strong = strongMentions_.value(name, 0);
        const bool confirmed = confirmedNames_.contains(name);
        // An everyday word is only a name when explicitly @mentioned or
        // addressed ("约了周末", "告诉小雨"), never from generic conversation.
        bool drop = !explicitMention && isEverydayWord(name) && strong == 0;
        if (!drop && !explicitMention && !confirmed && strong == 0) {
            // A self-chosen nickname that looks like a dictionary word (noun,
            // verb, time word) is ambiguous; keep it only when its standalone
            // mentions account for all of its uses. Remarks are deliberately
            // assigned by the account owner and keep their evidence.
            const auto tag = wordTag(name);
            const bool dictionaryWord = !tag.isEmpty() && tag != QStringLiteral("x")
                && !tag.startsWith(QStringLiteral("nr"));
            const int rank = index.rankByWord.value(name, 0);
            const int wordTotal = rank > 0 ? index.ranking.at(rank - 1).total() : 0;
            drop = dictionaryWord && wordTotal > weak;
        }
        if (drop) it = counts.erase(it);
        else ++it;
    }
}
} // namespace ksana::ui
