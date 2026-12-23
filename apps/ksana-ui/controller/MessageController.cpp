#include "controller/MessageController.h"

#include "service/ChatEmoticons.h"
#include "service/UiPaths.h"

#include <ksana/ksana.h>

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtConcurrent>
#include <QVariantMap>
#include <QXmlStreamReader>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

struct MessageHistory {
    MessageHistory(const std::vector<std::filesystem::path>& paths,
        const ksana::core::message_export_options& options, const MessageController::Request& request)
        : archive(paths, options), emoticons(request.accountRoot, request.emoticonDbPath),
          self(request.selfUsername), accountRoot(request.accountRoot), emoticonDb(request.emoticonDbPath) {}

    ksana::core::chat_history archive;
    ksana::ui::ChatEmoticons emoticons;
    QString self, accountRoot, emoticonDb;
    // A page may still be finishing in the pool after switching conversations.
    std::mutex stickerMutex;
};

namespace {

QString seconds_to_text(std::int64_t seconds)
{
    if (seconds <= 0) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(seconds).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

QString qs(std::string_view value)
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QString firstNonEmpty(std::initializer_list<QString> values)
{
    for (const auto& value : values) {
        if (!value.trimmed().isEmpty()) {
            return value;
        }
    }
    return {};
}

QString conversationTitle(const ksana::core::exported_chat_message& exported)
{
    const auto& message = exported.message;
    if (exported.enrichment.room) {
        return QString::fromStdString(exported.enrichment.room->display_name);
    }
    if (exported.enrichment.conversation_contact) {
        return QString::fromStdString(exported.enrichment.conversation_contact->display_name);
    }
    return QString::fromStdString(message.conversation);
}

QString senderDisplayName(const ksana::core::exported_chat_message& exported)
{
    if (exported.enrichment.room_member && !exported.enrichment.room_member->room_display_name.empty()) {
        return QString::fromStdString(exported.enrichment.room_member->room_display_name);
    }
    if (exported.enrichment.sender) {
        return QString::fromStdString(exported.enrichment.sender->display_name);
    }
    return QString::fromStdString(exported.message.sender);
}

QString messageKindLabel(std::string_view kind)
{
    if (kind == "image") {
        return QStringLiteral("[图片]");
    }
    if (kind == "voice") {
        return QStringLiteral("[语音]");
    }
    if (kind == "video") {
        return QStringLiteral("[视频]");
    }
    if (kind == "emoticon") {
        return QStringLiteral("[表情]");
    }
    if (kind == "file") {
        return QStringLiteral("[文件]");
    }
    if (kind == "location") {
        return QStringLiteral("[位置]");
    }
    if (kind == "contact") {
        return QStringLiteral("[名片]");
    }
    if (kind == "system") {
        return QStringLiteral("[系统消息]");
    }
    if (kind == "app") {
        return QStringLiteral("[分享]");
    }
    return QStringLiteral("[消息]");
}

QString quotedXmlSummary(const QString& source)
{
    QXmlStreamReader xml(source);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isDTD()) {
            break;
        }
        if (!xml.isStartElement()) {
            continue;
        }
        const auto tag = xml.name();
        if (tag == u"img") {
            return messageKindLabel("image");
        }
        if (tag == u"voicemsg") {
            return messageKindLabel("voice");
        }
        if (tag == u"videomsg") {
            return messageKindLabel("video");
        }
        if (tag == u"emoji" || tag == u"emoticon") {
            return messageKindLabel("emoticon");
        }
        if (tag == u"appmsg") {
            // Only the direct title belongs to this reply, not an older nested reference.
            while (xml.readNextStartElement()) {
                if (xml.name() == u"title") {
                    return xml.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
                }
                xml.skipCurrentElement();
            }
            break;
        }
    }
    return {};
}

QString quoteSummary(const ksana::core::chat_message_reference& reference)
{
    using namespace ksana::core;
    const auto kind = classify_chat_message(reference.source_type, 0, {});
    if (kind != chat_message_kind::text && kind != chat_message_kind::app && kind != chat_message_kind::unknown) {
        return messageKindLabel(chat_message_kind_name(kind));
    }

    auto text = QString::fromStdString(reference.source_content).trimmed();
    static const QRegularExpression markup(
        QStringLiteral(R"(<(?:\?xml|!DOCTYPE|!\[CDATA\[|(?:msg|appmsg|refermsg|sysmsg|img|voicemsg|videomsg|emoji|emoticon)\b))"),
        QRegularExpression::CaseInsensitiveOption);
    if (text.contains(markup)) {
        text = quotedXmlSummary(text);
    }
    if (text.isEmpty() || text.contains(markup)) {
        return QStringLiteral("[原消息不可用]");
    }
    return ksana::ui::renderInlineEmoji(text);
}

QString readableContent(const ksana::core::chat_message& message)
{
    const auto kindName = ksana::core::chat_message_kind_name(message.kind);
    if (message.kind == ksana::core::chat_message_kind::text) {
        return ksana::ui::renderInlineEmoji(QString::fromStdString(message.content));
    }
    if (message.image) {
        return QStringLiteral("[图片]");
    }
    if (message.video) {
        return QStringLiteral("[视频]");
    }
    if (message.location) {
        const QString label = firstNonEmpty({
            QString::fromStdString(message.location->label),
            QString::fromStdString(message.location->poi_name),
            QString::fromStdString(message.location->city_name),
        });
        return label.isEmpty() ? QStringLiteral("[位置]") : QStringLiteral("[位置] %1").arg(label);
    }
    if (message.contact) {
        const QString name = firstNonEmpty({
            QString::fromStdString(message.contact->nickname),
            QString::fromStdString(message.contact->alias),
            QString::fromStdString(message.contact->username),
        });
        return name.isEmpty() ? QStringLiteral("[名片]") : QStringLiteral("[名片] %1").arg(name);
    }
    if (message.system) {
        const QString text = firstNonEmpty({
            QString::fromStdString(message.system->revoke_replace_message),
            QString::fromStdString(message.system->title),
            QString::fromStdString(message.system->description),
        });
        return text.isEmpty() ? QStringLiteral("[系统消息]") : text;
    }
    if (message.app) {
        const QString title = firstNonEmpty({
            QString::fromStdString(message.app->title),
            QString::fromStdString(message.app->file_name),
            QString::fromStdString(message.app->description),
            QString::fromStdString(message.app->source_display_name),
            QString::fromStdString(message.app->app_name),
        });
        if (message.app->kind == ksana::core::chat_message_app_kind::mini_program) {
            return title.isEmpty() ? QStringLiteral("[小程序]") : QStringLiteral("[小程序] %1").arg(title);
        }
        if (message.app->kind == ksana::core::chat_message_app_kind::file) {
            return title.isEmpty() ? QStringLiteral("[文件]") : QStringLiteral("[文件] %1").arg(title);
        }
        if (message.app->kind == ksana::core::chat_message_app_kind::link) {
            return title.isEmpty() ? QStringLiteral("[链接]") : QStringLiteral("[链接] %1").arg(title);
        }
        return title.isEmpty() ? messageKindLabel(kindName) : QStringLiteral("%1 %2").arg(messageKindLabel(kindName), title);
    }
    if (!message.content.empty() && message.content.find('<') == std::string::npos) {
        return QString::fromStdString(message.content);
    }
    return messageKindLabel(kindName);
}

QUrl localAvatarUrl(const std::optional<ksana::core::chat_avatar_profile>& avatar)
{
    if (!avatar || avatar->path.empty()) {
        return {};
    }
    return QUrl::fromLocalFile(ksana::ui::pathToQString(std::filesystem::absolute(avatar->path)));
}

ChatMessageListEntry makeEntry(MessageHistory& history, const ksana::core::exported_chat_message& exported)
{
    const auto& message = exported.message;
    ChatMessageListEntry entry;
    entry.kind = qs(ksana::core::chat_message_kind_name(message.kind));
    entry.conversation = QString::fromStdString(message.conversation);
    entry.sender = QString::fromStdString(message.sender);
    entry.conversationTitle = firstNonEmpty({conversationTitle(exported), entry.conversation});
    entry.displayName = firstNonEmpty({senderDisplayName(exported), entry.sender});
    if (message.reference || (message.app && message.app->kind == ksana::core::chat_message_app_kind::reference)) {
        const auto reference = message.reference.value_or(ksana::core::chat_message_reference{});
        entry.kind = QStringLiteral("reference");
        const auto reply = message.app ? QString::fromStdString(message.app->title) : QString{};
        entry.content = reply.trimmed().isEmpty() ? QStringLiteral("[回复]") : ksana::ui::renderInlineEmoji(reply);
        const auto username = QString::fromStdString(reference.source_username);
        entry.quoteAuthor = firstNonEmpty({
            QString::fromStdString(reference.source_display_name).simplified(),
            !username.isEmpty() && username == history.self ? QStringLiteral("我") : QString{},
            username == entry.conversation && !message.is_group ? entry.conversationTitle : QString{},
            username,
        });
        entry.quoteText = quoteSummary(reference);
    } else if (message.kind == ksana::core::chat_message_kind::emoticon) {
        const std::lock_guard lock(history.stickerMutex);
        entry.sticker = history.emoticons.resolve(QString::fromStdString(message.content));
        entry.content = messageKindLabel("emoticon");
        if (!entry.sticker.caption.isEmpty()) {
            entry.content += ' ' + entry.sticker.caption;
        } else if (!message.content.empty() && message.content.find('<') == std::string::npos) {
            entry.content = QString::fromStdString(message.content);
        }
    } else {
        entry.content = readableContent(message);
    }
    if (entry.content.isEmpty()) {
        entry.content = entry.kind;
    }
    entry.sourceTable = QString::fromStdString(message.source_table);
    entry.createTime = seconds_to_text(message.create_time);
    entry.outgoing = message.is_outgoing;
    entry.group = message.is_group;
    entry.conversationAvatarUrl = localAvatarUrl(exported.enrichment.conversation_avatar);
    entry.senderAvatarUrl = localAvatarUrl(exported.enrichment.sender_avatar);
    if (!entry.group && !entry.outgoing && entry.senderAvatarUrl.isEmpty()) {
        entry.senderAvatarUrl = entry.conversationAvatarUrl;
    }
    return entry;
}

QVector<ChatMessageListEntry> readPage(MessageHistory& history, const QString& id, int offset, int limit)
{
    QVector<ChatMessageListEntry> entries;
    for (const auto& message : history.archive.page(id.toStdString(), offset, limit)) {
        entries.push_back(makeEntry(history, message));
    }
    return entries;
}

MessageController::Result load_messages_worker(MessageController::Request request)
{
    MessageController::Result result;
    if (request.paths.isEmpty()) {
        result.status = QStringLiteral("Choose a decrypted message sqlite first");
        return result;
    }
    ksana::core::message_export_options options;
    if (!request.contactsDbPath.trimmed().isEmpty()) {
        options.contacts_db_path = ksana::ui::qStringToPath(request.contactsDbPath);
    }
    if (!request.headImagesDbPath.trimmed().isEmpty()) {
        options.head_images_db_path = ksana::ui::qStringToPath(request.headImagesDbPath);
    }
    if (!request.avatarOutputDir.trimmed().isEmpty()) {
        options.avatar_output_dir = ksana::ui::qStringToPath(request.avatarOutputDir);
    }
    options.self_username = request.selfUsername.toStdString();
    options.group_only = request.groupOnly;
    try {
        std::vector<std::filesystem::path> paths;
        for (const auto& path : request.paths) {
            paths.push_back(ksana::ui::qStringToPath(path));
        }
        result.history = std::make_shared<MessageHistory>(paths, options, request);
        for (const auto& summary : result.history->archive.conversations()) {
            auto entry = makeEntry(*result.history, summary.latest);
            ChatConversationListEntry conversation;
            conversation.id = entry.conversation;
            conversation.title = entry.conversationTitle;
            conversation.group = entry.group;
            conversation.avatarUrl = entry.conversationAvatarUrl;
            conversation.lastTime = entry.createTime;
            conversation.messageCount = static_cast<int>(summary.count);
            conversation.preview = entry.content;
            if (entry.group && !entry.displayName.isEmpty() && !entry.outgoing) {
                conversation.preview.prepend(entry.displayName + QStringLiteral(": "));
            }
            result.total += conversation.messageCount;
            result.conversations.push_back(std::move(conversation));
            result.previews.push_back(std::move(entry));
        }
        if (!result.conversations.isEmpty()) {
            result.thread = readPage(*result.history, result.conversations.first().id, 0, request.limitPerTable);
        }
        result.status = QStringLiteral("Loaded %1 message(s)").arg(result.total);
    }
    catch (const std::exception& error) {
        result = {};
        result.status = QStringLiteral("Message history failed: ") + QString::fromUtf8(error.what());
    }
    return result;
}

MessageController::HeatmapResult build_heatmap(MessageController::HeatmapRequest request)
{
    MessageController::HeatmapResult result;
    result.conversationId = request.conversationId;

    constexpr int weeks = 53;
    const QDate today = QDate::currentDate();
    const QDate weekMonday = today.addDays(1 - today.dayOfWeek());
    const QDate start = weekMonday.addDays(-(weeks - 1) * 7);
    result.rangeText = QStringLiteral("%1 至 %2")
        .arg(start.toString(Qt::ISODate), today.toString(Qt::ISODate));

    const qint64 epochJulianDay = QDate(1970, 1, 1).toJulianDay();
    std::vector<int> dayCounts(weeks * 7, 0);
    try {
        const auto counts = request.history->archive.daily_counts(request.conversationId.toStdString(),
            start.startOfDay().toSecsSinceEpoch(), today.addDays(1).startOfDay().toSecsSinceEpoch());
        for (const auto& item : counts) {
            const QDate date = QDate::fromJulianDay(epochJulianDay + item.day);
            const int offset = static_cast<int>(start.daysTo(date));
            if (offset < 0 || offset >= weeks * 7 || date > today) {
                continue;
            }
            dayCounts[static_cast<std::size_t>(offset)] = static_cast<int>(
                std::min<std::size_t>(item.count, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        }
    }
    catch (const std::exception& error) {
        result.error = QString::fromUtf8(error.what());
    }

    int maxCount = 0;
    int totalCount = 0;
    int activeDays = 0;
    int longestStreak = 0;
    int currentStreak = 0;
    for (int offset = 0; offset < weeks * 7; ++offset) {
        const QDate date = start.addDays(offset);
        if (date > today) {
            break;
        }
        const int count = dayCounts[static_cast<std::size_t>(offset)];
        if (count <= 0) {
            currentStreak = 0;
            continue;
        }
        ++activeDays;
        maxCount = std::max(maxCount, count);
        totalCount = std::min(totalCount + count, std::numeric_limits<int>::max());
        ++currentStreak;
        longestStreak = std::max(longestStreak, currentStreak);
    }

    const double maxLog = std::log(static_cast<double>(maxCount) + 1.0);
    result.cells.reserve(weeks * 7);
    for (int offset = 0; offset < weeks * 7; ++offset) {
        const QDate date = start.addDays(offset);
        const int count = dayCounts[static_cast<std::size_t>(offset)];
        int level = 0;
        if (count > 0 && maxLog > 0.0) {
            const double scaled = 4.0 * std::log(static_cast<double>(count) + 1.0) / maxLog;
            level = 1 + std::clamp(static_cast<int>(std::floor(scaled)), 0, 3);
        }
        QVariantMap cell;
        cell.insert(QStringLiteral("date"), date.toString(QStringLiteral("yyyy-MM-dd")));
        cell.insert(QStringLiteral("count"), count);
        cell.insert(QStringLiteral("level"), level);
        cell.insert(QStringLiteral("future"), date > today);
        result.cells.push_back(std::move(cell));
    }

    QVector<QPair<int, QString>> monthLabels;
    for (QDate date = start; date <= today; date = date.addDays(1)) {
        if (date.day() != 1) {
            continue;
        }
        const int column = static_cast<int>(start.daysTo(date)) / 7;
        monthLabels.append({column, QStringLiteral("%1月").arg(date.month())});
    }
    if (monthLabels.isEmpty() || monthLabels.first().first >= 3) {
        monthLabels.prepend({0, QStringLiteral("%1月").arg(start.month())});
    }
    result.monthLabels.reserve(monthLabels.size());
    for (const auto& [column, text] : monthLabels) {
        QVariantMap label;
        label.insert(QStringLiteral("column"), column);
        label.insert(QStringLiteral("text"), text);
        result.monthLabels.push_back(std::move(label));
    }

    result.totalCount = totalCount;
    result.activeDays = activeDays;
    result.maxCount = maxCount;
    result.longestStreak = longestStreak;
    return result;
}

} // namespace

MessageController::MessageController(QObject* parent)
    : QObject(parent)
    , avatarOutputDir_(ksana::ui::defaultWorkspacePath(QStringLiteral("avatars")))
{
    filteredConversations_.setSourceModel(&conversationModel_);
    filteredConversations_.setFilterRole(ChatConversationListModel::SearchRole);
    filteredConversations_.setFilterCaseSensitivity(Qt::CaseInsensitive);
}

MessageController::~MessageController()
{
    cancelPage();
    cancelHeatmap();
    if (watcher_) {
        watcher_->cancel();
        watcher_->waitForFinished();
    }
}

ChatMessageListModel* MessageController::messageModel() { return &messageModel_; }
ChatConversationListModel* MessageController::conversationModel() { return &conversationModel_; }
ChatMessageListModel* MessageController::threadMessageModel() { return &threadMessageModel_; }
bool MessageController::busy() const noexcept { return busy_; }
QString MessageController::messageDbPath() const { return paths_.value(0); }
QString MessageController::contactsDbPath() const { return contactsDbPath_; }
QString MessageController::headImagesDbPath() const { return headImagesDbPath_; }
QString MessageController::avatarOutputDir() const { return avatarOutputDir_; }
QString MessageController::selfUsername() const { return selfUsername_; }
bool MessageController::groupOnly() const noexcept { return groupOnly_; }
int MessageController::limitPerTable() const noexcept { return limitPerTable_; }
int MessageController::exportedCount() const noexcept { return exportedCount_; }
int MessageController::conversationCount() const noexcept { return conversationModel_.rowCount(); }
QString MessageController::selectedConversationId() const { return selectedConversationId_; }
QString MessageController::selectedConversationTitle() const { return selectedConversationTitle_; }
QUrl MessageController::selectedConversationAvatarUrl() const
{
    return selectedAvatar_;
}

bool MessageController::selectedConversationGroup() const noexcept { return selectedConversationGroup_; }
int MessageController::selectedConversationMessageCount() const noexcept { return selectedConversationMessageCount_; }
QString MessageController::status() const { return status_; }
bool MessageController::heatmapBusy() const noexcept { return heatmapBusy_; }
QString MessageController::heatmapConversationId() const { return heatmapConversationId_; }
QString MessageController::heatmapTitle() const { return heatmapTitle_; }
QString MessageController::heatmapRangeText() const { return heatmapRangeText_; }
QString MessageController::heatmapError() const { return heatmapError_; }
QVariantList MessageController::heatmapCells() const { return heatmapCells_; }
QVariantList MessageController::heatmapMonthLabels() const { return heatmapMonthLabels_; }
int MessageController::heatmapTotalCount() const noexcept { return heatmapTotalCount_; }
int MessageController::heatmapActiveDays() const noexcept { return heatmapActiveDays_; }
int MessageController::heatmapMaxCount() const noexcept { return heatmapMaxCount_; }
int MessageController::heatmapLongestStreak() const noexcept { return heatmapLongestStreak_; }

void MessageController::setMessageDbPath(const QString& value)
{
    const QStringList paths = value.trimmed().isEmpty() ? QStringList{} : QStringList{QDir::fromNativeSeparators(value)};
    if (paths_ != paths) {
        paths_ = paths;
        emit optionsChanged();
    }
}

void MessageController::useMessageArtifacts(const QStringList& paths)
{
    // Restrict discovery to this account's artifact list, never the output directory.
    static const QRegularExpression normal(QStringLiteral(
        R"(^(?:\d+_)?(?:message|msg)(?:_?\d+)?(?:\.db)?\.sqlite$)"),
        QRegularExpression::CaseInsensitiveOption);
    QStringList matches;
    for (const auto& path : paths) {
        const auto normalized = QDir::fromNativeSeparators(path);
        if (normal.match(QFileInfo(normalized).fileName()).hasMatch() && !matches.contains(normalized)) {
            matches.append(normalized);
        }
    }
    matches.sort(Qt::CaseInsensitive);
    if (paths_ != matches) {
        paths_ = std::move(matches);
        emit optionsChanged();
    }
}

void MessageController::setContactsDbPath(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (contactsDbPath_ == normalized) {
        return;
    }
    contactsDbPath_ = normalized;
    emit optionsChanged();
}

void MessageController::setHeadImagesDbPath(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (headImagesDbPath_ == normalized) {
        return;
    }
    headImagesDbPath_ = normalized;
    emit optionsChanged();
}

void MessageController::setAvatarOutputDir(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (avatarOutputDir_ == normalized) {
        return;
    }
    avatarOutputDir_ = normalized;
    emit optionsChanged();
}

void MessageController::setSelfUsername(const QString& value)
{
    if (selfUsername_ == value) {
        return;
    }
    selfUsername_ = value;
    emit optionsChanged();
}

void MessageController::setGroupOnly(bool value)
{
    if (groupOnly_ == value) {
        return;
    }
    groupOnly_ = value;
    emit optionsChanged();
}

void MessageController::setLimitPerTable(int value)
{
    const int normalized = std::max(1, value);
    if (limitPerTable_ == normalized) {
        return;
    }
    limitPerTable_ = normalized;
    emit optionsChanged();
}

void MessageController::filterConversations(const QString& query)
{
    const auto raw = query.trimmed();
    const auto display = ksana::ui::renderInlineEmoji(raw);
    if (raw == display) {
        filteredConversations_.setFilterFixedString(raw);
    } else {
        filteredConversations_.setFilterRegularExpression(
            QRegularExpression::escape(raw) + '|' + QRegularExpression::escape(display));
    }
}

void MessageController::loadMessages(const QString& emoticonDbPath)
{
    if (busy_) {
        return;
    }
    clear();
    setBusy(true);
    setStatus(QStringLiteral("Loading messages"));
    Request request{
        .paths = paths_,
        .contactsDbPath = contactsDbPath_,
        .headImagesDbPath = headImagesDbPath_,
        .emoticonDbPath = emoticonDbPath,
        .accountRoot = accountRoot_,
        .avatarOutputDir = avatarOutputDir_.isEmpty() ? QString{} :
            ksana::ui::accountDirectory(avatarOutputDir_, QStringLiteral("avatars"), accountSubdirectory_),
        .selfUsername = selfUsername_,
        .groupOnly = groupOnly_,
        .limitPerTable = limitPerTable_,
    };
    watcher_ = new QFutureWatcher<Result>(this);
    connect(watcher_, &QFutureWatcher<Result>::finished, this, [this]() {
        auto result = watcher_->result();
        watcher_->deleteLater();
        watcher_ = nullptr;
        finish(std::move(result));
    });
    watcher_->setFuture(QtConcurrent::run(load_messages_worker, std::move(request)));
}

void MessageController::selectConversation(const QString& conversationId)
{
    if (!history_ || selectedConversationId_ == conversationId) {
        return;
    }
    for (const auto& conversation : conversationModel_.entries()) {
        if (conversation.id == conversationId) {
            cancelPage();
            threadMessageModel_.clear();
            setSelection(conversation);
            startPage(0);
            return;
        }
    }
}

bool MessageController::hasOlderMessages() const
{
    const int loaded = threadMessageModel_.rowCount();
    return loaded > 0 && loaded < selectedConversationMessageCount_;
}

void MessageController::loadOlderMessages()
{
    if (history_ && !pageWatcher_ && (hasOlderMessages() || !pageError_.isEmpty())) {
        startPage(threadMessageModel_.rowCount());
    }
}

void MessageController::cancelPage()
{
    if (pageWatcher_) {
        pageWatcher_->disconnect(this);
        pageWatcher_->cancel();
        pageWatcher_->deleteLater();
        pageWatcher_ = nullptr;
    }
    pageError_.clear();
}

void MessageController::startPage(int offset)
{
    pageError_.clear();
    auto* watcher = new QFutureWatcher<Page>(this);
    pageWatcher_ = watcher;
    connect(watcher, &QFutureWatcher<Page>::finished, this, [this, watcher, offset]() {
        if (pageWatcher_ != watcher) {
            return;
        }
        auto page = watcher->result();
        if (!page.error.isEmpty()) {
            pageError_ = std::move(page.error);
        } else if (offset == 0) {
            threadMessageModel_.setEntries(std::move(page.entries));
            emit threadReady();
        } else {
            emit prependingHistory(static_cast<int>(page.entries.size()));
            threadMessageModel_.prependEntries(std::move(page.entries));
            emit historyPrepended();
        }
        watcher->deleteLater();
        pageWatcher_ = nullptr;
        emit pagingChanged();
    });
    watcher->setFuture(QtConcurrent::run([history = history_, id = selectedConversationId_, offset, limit = limitPerTable_]() {
        Page page;
        try {
            page.entries = readPage(*history, id, offset, limit);
        } catch (const std::exception& error) {
            page.error = QString::fromUtf8(error.what());
        }
        return page;
    }));
    emit pagingChanged();
}

bool MessageController::openGlobalAnalysis()
{
    if (!history_ || conversationModel_.entries().isEmpty()) return false;
    globalAnalysis_.openGlobal(history_->archive, conversationModel_.entries());
    return true;
}

bool MessageController::openAnalysis(const QString& conversationId, int range)
{
    if (!history_ || conversationId.isEmpty()) return false;
    for (const auto& conversation : conversationModel_.entries()) {
        if (conversation.id == conversationId) {
            analysis_.open(history_->archive, conversation.id, conversation.title,
                conversation.avatarUrl, conversation.messageCount, range, history_->accountRoot, history_->emoticonDb);
            return true;
        }
    }
    return false;
}

void MessageController::openHeatmap(const QString& conversationId, const QString& title)
{
    if (conversationId.trimmed().isEmpty() || !history_) {
        return;
    }

    cancelHeatmap();
    heatmapConversationId_ = conversationId;
    heatmapTitle_ = title.trimmed().isEmpty() ? conversationId : title.trimmed();
    heatmapBusy_ = true;
    heatmapRangeText_.clear();
    heatmapError_.clear();
    heatmapCells_.clear();
    heatmapMonthLabels_.clear();
    heatmapTotalCount_ = 0;
    heatmapActiveDays_ = 0;
    heatmapMaxCount_ = 0;
    heatmapLongestStreak_ = 0;
    emit heatmapChanged();

    heatmapWatcher_ = new QFutureWatcher<HeatmapResult>(this);
    connect(heatmapWatcher_, &QFutureWatcher<HeatmapResult>::finished, this, [this]() {
        if (!heatmapWatcher_) {
            return;
        }
        auto result = heatmapWatcher_->result();
        heatmapWatcher_->deleteLater();
        heatmapWatcher_ = nullptr;
        if (result.conversationId != heatmapConversationId_) {
            return;
        }
        heatmapBusy_ = false;
        heatmapRangeText_ = std::move(result.rangeText);
        heatmapError_ = std::move(result.error);
        heatmapCells_ = std::move(result.cells);
        heatmapMonthLabels_ = std::move(result.monthLabels);
        heatmapTotalCount_ = result.totalCount;
        heatmapActiveDays_ = result.activeDays;
        heatmapMaxCount_ = result.maxCount;
        heatmapLongestStreak_ = result.longestStreak;
        emit heatmapChanged();
    });
    heatmapWatcher_->setFuture(QtConcurrent::run(build_heatmap, HeatmapRequest{
        .history = history_,
        .conversationId = conversationId,
    }));
}

void MessageController::clearHeatmap()
{
    resetHeatmap();
}

void MessageController::cancelHeatmap()
{
    if (!heatmapWatcher_) {
        return;
    }
    heatmapWatcher_->disconnect(this);
    heatmapWatcher_->cancel();
    heatmapWatcher_->deleteLater();
    heatmapWatcher_ = nullptr;
}

void MessageController::resetHeatmap()
{
    cancelHeatmap();
    if (heatmapConversationId_.isEmpty() && !heatmapBusy_ && heatmapCells_.isEmpty()
        && heatmapError_.isEmpty() && heatmapTitle_.isEmpty()) {
        return;
    }
    heatmapBusy_ = false;
    heatmapConversationId_.clear();
    heatmapTitle_.clear();
    heatmapRangeText_.clear();
    heatmapError_.clear();
    heatmapCells_.clear();
    heatmapMonthLabels_.clear();
    heatmapTotalCount_ = 0;
    heatmapActiveDays_ = 0;
    heatmapMaxCount_ = 0;
    heatmapLongestStreak_ = 0;
    emit heatmapChanged();
}

void MessageController::resetAccount(const QString& subdirectory, const QString& accountRoot)
{
    clear();
    accountSubdirectory_ = subdirectory;
    accountRoot_ = accountRoot;
    setMessageDbPath({});
    setContactsDbPath({});
    setHeadImagesDbPath({});
    setSelfUsername({});
}

void MessageController::clear()
{
    globalAnalysis_.clear();
    analysis_.clear();
    resetHeatmap();
    cancelPage();
    if (watcher_) {
        watcher_->disconnect(this);
        watcher_->cancel();
        watcher_->deleteLater();
        watcher_ = nullptr;
    }
    history_.reset();
    selectedAvatar_.clear();
    messageModel_.clear();
    conversationModel_.clear();
    threadMessageModel_.clear();
    exportedCount_ = 0;
    selectedConversationId_.clear();
    selectedConversationTitle_.clear();
    selectedConversationGroup_ = false;
    selectedConversationMessageCount_ = 0;
    setStatus(QStringLiteral("Ready"));
    setBusy(false);
    emit pagingChanged();
    emit conversationChanged();
    emit summaryChanged();
}

void MessageController::setBusy(bool value)
{
    if (busy_ == value) {
        return;
    }
    busy_ = value;
    emit busyChanged();
}

void MessageController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void MessageController::setSelection(const ChatConversationListEntry& conversation)
{
    selectedConversationId_ = conversation.id;
    selectedConversationTitle_ = conversation.title;
    selectedConversationGroup_ = conversation.group;
    selectedConversationMessageCount_ = conversation.messageCount;
    selectedAvatar_ = conversation.avatarUrl;
    emit conversationChanged();
}

void MessageController::finish(Result result)
{
    history_ = std::move(result.history);
    exportedCount_ = result.total;
    messageModel_.setEntries(std::move(result.previews));
    conversationModel_.setEntries(std::move(result.conversations));
    if (conversationModel_.rowCount() > 0) {
        setSelection(conversationModel_.entries().first());
        threadMessageModel_.setEntries(std::move(result.thread));
        emit threadReady();
    }
    setStatus(std::move(result.status));
    emit pagingChanged();
    emit summaryChanged();
    setBusy(false);
}
