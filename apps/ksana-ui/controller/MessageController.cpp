#include "controller/MessageController.h"

#include "service/UiPaths.h"

#include <ksana/ksana.h>

#include <QDateTime>
#include <QDir>
#include <QtConcurrent>

#include <algorithm>
#include <stdexcept>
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
            entry.displayName = exported.enrichment.sender ? QString::fromStdString(exported.enrichment.sender->display_name)
                                                           : entry.sender;
            entry.content = QString::fromStdString(message.content);
            if (entry.content.isEmpty()) {
                entry.content = entry.kind;
            }
            entry.sourceTable = QString::fromStdString(message.source_table);
            entry.createTime = seconds_to_text(message.create_time);
            entry.outgoing = message.is_outgoing;
            entry.group = message.is_group;
            result.entries.push_back(std::move(entry));
        });
        result.status = QStringLiteral("Loaded %1 message(s)").arg(result.entries.size());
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
}

MessageController::~MessageController()
{
    if (watcher_) {
        watcher_->cancel();
        watcher_->waitForFinished();
    }
}

ChatMessageListModel* MessageController::messageModel() { return &messageModel_; }
bool MessageController::busy() const noexcept { return busy_; }
QString MessageController::messageDbPath() const { return messageDbPath_; }
QString MessageController::contactsDbPath() const { return contactsDbPath_; }
QString MessageController::headImagesDbPath() const { return headImagesDbPath_; }
QString MessageController::avatarOutputDir() const { return avatarOutputDir_; }
QString MessageController::selfUsername() const { return selfUsername_; }
bool MessageController::groupOnly() const noexcept { return groupOnly_; }
int MessageController::limitPerTable() const noexcept { return limitPerTable_; }
int MessageController::exportedCount() const noexcept { return exportedCount_; }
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
        .avatarOutputDir = avatarOutputDir_,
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

void MessageController::clear()
{
    if (busy_) {
        return;
    }
    messageModel_.clear();
    exportedCount_ = 0;
    setStatus(QStringLiteral("Ready"));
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

void MessageController::finish(Result result)
{
    setBusy(false);
    exportedCount_ = result.entries.size();
    messageModel_.setEntries(std::move(result.entries));
    setStatus(std::move(result.status));
    emit summaryChanged();
}
