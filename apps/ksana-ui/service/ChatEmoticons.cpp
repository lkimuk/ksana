#include "service/ChatEmoticons.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <sqlite3.h>

#include <memory>

namespace ksana::ui {
namespace {

bool validId(const QString& id)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[0-9a-fA-F]{32}\\z"));
    return pattern.match(id).hasMatch();
}

StickerImage inspectImage(const QString& path)
{
    const QFileInfo file(path);
    if (path.isEmpty() || !file.isAbsolute() || QDir::fromNativeSeparators(path).startsWith("//") || file.isSymLink()
        || !file.isFile() || file.size() <= 0 || file.size() > ChatEmoticons::maxBytes) {
        return {};
    }
    QImageReader reader(path);
    reader.setDecideFormatFromContent(true);
    const auto format = reader.format();
    if (format != "gif" && format != "png" && format != "jpeg" && format != "webp") {
        return {};
    }
    const auto size = reader.size();
    if (size.isEmpty() || size.width() > 4096 || size.height() > 4096 || reader.read().isNull()) {
        return {};
    }
    return {QUrl::fromLocalFile(path), size, format == "gif"};
}

} // namespace

QString renderInlineEmoji(const QString& text)
{
    if (!text.contains('[')) {
        return text;
    }
    static const QHash<QString, QString> emoji = [] {
        QHash<QString, QString> map;
        const auto add = [&](const QString& names, const QString& symbol) {
            for (const auto& name : names.split('|')) {
                map.insert(name.toLower(), symbol);
            }
        };
        add("微笑|Smile", "🙂"); add("撇嘴|Grimace", "😖"); add("色|Drool", "😍");
        add("发呆|Scowl", "😶"); add("得意|Cool", "😎"); add("流泪|Sob", "😢");
        add("害羞|Shy", "😊"); add("闭嘴|Silent", "🤐"); add("睡|睡觉|Sleep", "😴");
        add("大哭|Cry", "😭"); add("尴尬|Awkward", "😅"); add("发怒|Angry|Rage", "😡");
        add("调皮|Tongue", "😛"); add("呲牙|Grin", "😁"); add("惊讶|Surprise", "😮");
        add("难过|Frown", "🙁"); add("囧|Tension", "😣"); add("抓狂|Crazy", "😫");
        add("吐|Puke", "🤮"); add("偷笑|Chuckle", "🤭"); add("愉快|Joyful", "😄");
        add("白眼|Slight|RollEyes|翻白眼", "🙄"); add("傲慢|Smug", "😏"); add("困|Drowsy", "🥱");
        add("惊恐|Panic", "😨"); add("流汗|Sweat", "😓"); add("憨笑|Laugh", "😆");
        add("悠闲|Commando", "😌"); add("奋斗|Determined", "💪"); add("咒骂|Scold", "🤬");
        add("疑问|Shocked", "❓"); add("嘘|Shhh", "🤫"); add("晕|Dizzy", "😵");
        add("敲打|Hammer", "🔨"); add("再见|Bye", "👋"); add("擦汗|Wipe", "😅");
        add("鼓掌|Clap", "👏"); add("坏笑|Trick", "😏"); add("哈欠|Yawn", "🥱");
        add("鄙视|Pooh-pooh", "😒"); add("委屈|Shrunken", "🥺"); add("快哭了|TearingUp", "🥹");
        add("阴险|Sly", "😈"); add("亲亲|Kiss", "😘"); add("可怜|Whimper", "🥺");
        add("笑脸|Happy", "😃"); add("生病|Sick", "🤒"); add("脸红|Flushed", "😳");
        add("破涕为笑|TearsOfJoy|Joy", "😂"); add("恐惧|Terror", "😱"); add("失望|LetDown", "😞");
        add("无语|Duh", "😑"); add("嘿哈|Hey", "😄"); add("捂脸|Facepalm", "🤦");
        add("奸笑|Smirk", "😏"); add("机智|Smart", "🤓"); add("皱眉|Concerned", "😟");
        add("耶|Yeah", "✌️"); add("吃瓜|Onlooker", "🍉"); add("加油|GoForIt", "💪");
        add("汗|Sweats", "😓"); add("天啊|OMG", "😱"); add("Emm|思考|Thinking", "🤔");
        add("社会社会|Respect", "🤝"); add("旺柴|Doge", "🐶"); add("好的|NoProb", "👌");
        add("打脸|Slap", "🤦"); add("哇|Wow", "🤩"); add("翻白眼儿|Boring", "🙄");
        add("666|Awesome", "🤙"); add("让我看看|LetMeSee", "🫣"); add("叹气|Sigh", "😮‍💨");
        add("苦涩|Hurt", "🥲"); add("裂开|Broken", "💔"); add("爱心|Heart", "❤️");
        add("心碎|BrokenHeart", "💔"); add("嘴唇|Lips", "💋"); add("拥抱|Hug", "🤗");
        add("强|赞|ThumbsUp|Strong", "👍"); add("弱|ThumbsDown|Weak", "👎"); add("握手|Shake|Handshake", "🤝");
        add("胜利|Victory|Peace", "✌️"); add("抱拳|Salute", "🙏"); add("勾引|Beckon", "👋");
        add("拳头|Fist", "✊"); add("好的呀|OK|OkHand", "👌"); add("合十|Worship|Pray", "🙏");
        add("啤酒|Beer", "🍺"); add("咖啡|Coffee", "☕"); add("蛋糕|Cake", "🎂");
        add("玫瑰|Rose", "🌹"); add("凋谢|Wilt", "🥀"); add("菜刀|Cleaver", "🔪");
        add("炸弹|Bomb", "💣"); add("便便|Poop", "💩"); add("月亮|Moon", "🌙");
        add("太阳|Sun", "☀️"); add("庆祝|Party", "🎉"); add("礼物|Gift", "🎁");
        add("發|Rich", "🀅"); add("福|Blessing", "🧧");
        add("烟花|Fireworks", "🎆"); add("爆竹|Firecracker", "🧨"); add("猪头|Pig", "🐷");
        add("跳跳|Jump", "🕺"); add("转圈|Twirl", "💫"); add("西瓜|Watermelon", "🍉");
        return map;
    }();
    static const QRegularExpression token(QStringLiteral(R"(\[([^\[\]\r\n]{1,32})\])"));
    QString result;
    qsizetype start = 0;
    auto matches = token.globalMatch(text);
    while (matches.hasNext()) {
        const auto match = matches.next();
        const auto it = emoji.constFind(match.captured(1).toLower());
        if (it == emoji.cend()) {
            continue;
        }
        result += QStringView(text).sliced(start, match.capturedStart() - start);
        result += *it;
        start = match.capturedEnd();
    }
    return start == 0 ? text : result + text.sliced(start);
}

ChatEmoticons::ChatEmoticons(const QString& accountRoot, const QString& metadataPath)
    : root_(accountRoot), metadataPath_(metadataPath)
{
}

void ChatEmoticons::indexFiles()
{
    if (root_.isEmpty()) {
        return;
    }
    const auto index = [this](const QString& dir) {
        static const QRegularExpression filename(QStringLiteral(
            R"(^([a-f0-9]{32})(?:\.(?:gif|png|jpg|jpeg|webp|thumb|icon))?$)"),
            QRegularExpression::CaseInsensitiveOption);
        if (QFileInfo(dir).isSymLink()) {
            return;
        }
        QDirIterator it(dir, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const auto file = it.nextFileInfo();
            const auto match = filename.match(file.fileName());
            if (match.hasMatch()) {
                files_[match.captured(1).toLower()].append(file.absoluteFilePath());
            }
        }
    };
    const QDir account(root_);
    index(account.filePath("business/emoticon/Persist"));
    index(account.filePath("business/emoticon/PersistStore"));
    index(account.filePath("cache/Emoticon"));
    const QDir cache(account.filePath("cache"));
    for (const auto& folder : cache.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name | QDir::Reversed)) {
        index(cache.filePath(folder + "/Emoticon"));
    }
    index(account.filePath("business/emoticon/Thumb"));
    index(account.filePath("business/emoticon/ThumbStore"));
}

void ChatEmoticons::loadCaptions()
{
    if (metadataPath_.isEmpty()) {
        return;
    }
    sqlite3* handle = nullptr;
    const int rc = sqlite3_open_v2(metadataPath_.toUtf8().constData(), &handle, SQLITE_OPEN_READONLY, nullptr);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(handle, sqlite3_close);
    if (rc != SQLITE_OK) {
        return;
    }
    for (const auto* sql : {"SELECT md5, caption FROM kNonStoreEmoticonTable WHERE caption <> ''",
             "SELECT md5_, caption_ FROM kStoreEmoticonCaptionsTable WHERE caption_ <> '' ORDER BY language_ LIKE 'zh%' DESC"}) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(handle, sql, -1, &statement, nullptr) != SQLITE_OK) {
            continue;
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(statement, sqlite3_finalize);
        while (sqlite3_step(statement) == SQLITE_ROW) {
            const auto column = [statement](int i) {
                return QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(statement, i)));
            };
            const auto id = column(0).toLower();
            if (validId(id) && !captions_.contains(id)) {
                captions_.insert(id, column(1).simplified().left(64));
            }
        }
    }
}

StickerImage ChatEmoticons::findImage(const QString& id) const
{
    const auto paths = files_.value(id);
    for (const auto& path : paths) {
        const auto found = inspectImage(path);
        if (!found.url.isEmpty()) {
            return found;
        }
    }
    return {};
}

QStringList stickerIds(const QString& xml, QString* caption)
{
    QStringList ids;
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isDTD()) {
            return {};
        }
        if (!reader.isStartElement() || (reader.name() != u"emoji" && reader.name() != u"emoticon")) {
            continue;
        }
        const auto attrs = reader.attributes();
        if (caption) *caption = attrs.value("caption").toString().simplified().left(64);
        for (const auto* key : {"md5", "androidmd5", "iosmd5", "externmd5"}) {
            const auto id = attrs.value(QLatin1String(key)).toString().toLower();
            if (validId(id)) ids.append(id);
        }
        break;
    }
    return ids;
}

ChatSticker ChatEmoticons::resolve(const QString& xml)
{
    ChatSticker result;
    const auto ids = stickerIds(xml, &result.caption);
    for (const auto& id : ids) {
        if (!indexed_) {
            indexFiles();
            loadCaptions();
            indexed_ = true;
        }
        if (result.caption.isEmpty()) result.caption = captions_.value(id);
        if (!images_.contains(id)) images_.insert(id, findImage(id));
        result.image = images_.value(id);
        if (!result.image.url.isEmpty()) break;
    }
    return result;
}

} // namespace ksana::ui
