#include "controller/MessageController.h"

#include "service/UiPaths.h"

#include <ksana/ksana.h>

#include <QDateTime>
#include <QDir>
#include <QtConcurrent>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>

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
bool MessageController::selectedConversationGroup() const noexcept { return selectedConversationGroup_; }
int MessageController::selectedConversationMessageCount() const noexcept { return selectedConversationMessageCount_; }
QString MessageController::status() const { return status_; }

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
