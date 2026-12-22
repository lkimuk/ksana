#include "controller/MessageController.h"

#include "service/UiPaths.h"

#include <ksana/ksana.h>

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QtConcurrent>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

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

QString readableContent(const ksana::core::chat_message& message)
{
    const auto kindName = ksana::core::chat_message_kind_name(message.kind);
    if (message.kind == ksana::core::chat_message_kind::text) {
        return QString::fromStdString(message.content);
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
    if (message.reference) {
        const QString source = firstNonEmpty({
            QString::fromStdString(message.reference->source_content),
            QString::fromStdString(message.reference->source_display_name),
        });
        return source.isEmpty() ? QStringLiteral("[引用]") : QStringLiteral("[引用] %1").arg(source);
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

MessageController::Result load_messages_worker(MessageController::Request request)
{
    MessageController::Result result;
    if (request.messageDbPath.trimmed().isEmpty()) {
        result.status = QStringLiteral("Choose a decrypted message sqlite first");
        return result;
    }

    ksana::core::message_export_options options;
    options.message_db_path = ksana::ui::qStringToPath(request.messageDbPath);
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
    options.limit_per_table = std::max(1, request.limitPerTable);

    try {
        ksana::core::export_chat_messages(options, [&](ksana::core::exported_chat_message exported) {
            const auto& message = exported.message;
            ChatMessageListEntry entry;
            entry.kind = qs(ksana::core::chat_message_kind_name(message.kind));
            entry.conversation = QString::fromStdString(message.conversation);
            entry.sender = QString::fromStdString(message.sender);
            entry.conversationTitle = firstNonEmpty({conversationTitle(exported), entry.conversation});
            entry.displayName = firstNonEmpty({senderDisplayName(exported), entry.sender});
            entry.content = readableContent(message);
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
            if (entry.outgoing) {
                ++result.outgoingCount;
            }
            result.entries.push_back(std::move(entry));
        });
        result.status = QStringLiteral("Loaded %1 message(s), %2 outgoing")
                            .arg(result.entries.size())
                            .arg(result.outgoingCount);
    }
    catch (const std::exception& error) {
        result.status = QStringLiteral("Message export failed: ") + QString::fromUtf8(error.what());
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
        ksana::core::chat_frequency_options options;
        options.message_db_path = ksana::ui::qStringToPath(request.messageDbPath);
        options.conversation = request.conversationId.toStdString();
        options.from_time = start.startOfDay().toSecsSinceEpoch();
        options.to_time = today.addDays(1).startOfDay().toSecsSinceEpoch();
        for (const auto& item : ksana::core::summarize_chat_message_daily_counts(options)) {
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
QString MessageController::messageDbPath() const { return messageDbPath_; }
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
    const auto& thread = threadMessageModel_.entries();
    return thread.isEmpty() ? QUrl{} : thread.first().conversationAvatarUrl;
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
    const auto normalized = QDir::fromNativeSeparators(value);
    if (messageDbPath_ == normalized) {
        return;
    }
    messageDbPath_ = normalized;
    emit optionsChanged();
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

void MessageController::loadMessages()
{
    if (busy_) {
        return;
    }
    setBusy(true);
    setStatus(QStringLiteral("Loading messages"));
    Request request{
        .messageDbPath = messageDbPath_,
        .contactsDbPath = contactsDbPath_,
        .headImagesDbPath = headImagesDbPath_,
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
    if (selectedConversationId_ == conversationId) {
        return;
    }
    selectedConversationId_ = conversationId;
    updateThreadMessages();
}

void MessageController::openHeatmap(const QString& conversationId, const QString& title)
{
    if (conversationId.trimmed().isEmpty() || messageDbPath_.trimmed().isEmpty()) {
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
        .messageDbPath = messageDbPath_,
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

void MessageController::resetAccount(const QString& subdirectory)
{
    clear();
    accountSubdirectory_ = subdirectory;
    setMessageDbPath({});
    setContactsDbPath({});
    setHeadImagesDbPath({});
    setSelfUsername({});
}

void MessageController::clear()
{
    resetHeatmap();
    if (busy_) {
        return;
    }
    messageModel_.clear();
    conversationModel_.clear();
    threadMessageModel_.clear();
    exportedCount_ = 0;
    selectedConversationId_.clear();
    selectedConversationTitle_.clear();
    selectedConversationGroup_ = false;
    selectedConversationMessageCount_ = 0;
    setStatus(QStringLiteral("Ready"));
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

void MessageController::rebuildConversations()
{
    QVector<ChatConversationListEntry> conversations;
    for (const auto& message : messageModel_.entries()) {
        if (message.conversation.isEmpty()) {
            continue;
        }

        auto iter = std::find_if(conversations.begin(), conversations.end(), [&](const auto& item) {
            return item.id == message.conversation;
        });
        if (iter == conversations.end()) {
            ChatConversationListEntry conversation;
            conversation.id = message.conversation;
            conversation.title = firstNonEmpty({message.conversationTitle, message.conversation});
            conversation.group = message.group;
            conversation.avatarUrl = message.conversationAvatarUrl;
            iter = conversations.insert(conversations.end(), std::move(conversation));
        }

        ++iter->messageCount;
        if (iter->lastTime.isEmpty() || message.createTime > iter->lastTime) {
            iter->lastTime = message.createTime;
            iter->preview = message.content;
            if (message.group && !message.displayName.isEmpty() && !message.outgoing) {
                iter->preview = message.displayName + QStringLiteral(": ") + message.content;
            }
        }
    }

    std::sort(conversations.begin(), conversations.end(), [](const auto& left, const auto& right) {
        return left.lastTime > right.lastTime;
    });
    conversationModel_.setEntries(std::move(conversations));

    if (conversationModel_.rowCount() > 0) {
        const auto index = conversationModel_.index(0, 0);
        selectedConversationId_ =
            conversationModel_.data(index, ChatConversationListModel::IdRole).toString();
    }
    else {
        selectedConversationId_.clear();
    }
    updateThreadMessages();
}

void MessageController::updateThreadMessages()
{
    QVector<ChatMessageListEntry> thread;
    selectedConversationTitle_.clear();
    selectedConversationGroup_ = false;

    for (const auto& message : messageModel_.entries()) {
        if (message.conversation != selectedConversationId_) {
            continue;
        }
        if (selectedConversationTitle_.isEmpty()) {
            selectedConversationTitle_ = firstNonEmpty({message.conversationTitle, message.conversation});
            selectedConversationGroup_ = message.group;
        }
        thread.push_back(message);
    }

    std::sort(thread.begin(), thread.end(), [](const auto& left, const auto& right) {
        return left.createTime < right.createTime;
    });
    selectedConversationMessageCount_ = thread.size();
    threadMessageModel_.setEntries(std::move(thread));
    emit conversationChanged();
}

void MessageController::finish(Result result)
{
    setBusy(false);
    exportedCount_ = result.entries.size();
    messageModel_.setEntries(std::move(result.entries));
    rebuildConversations();
    setStatus(std::move(result.status));
    emit summaryChanged();
}
