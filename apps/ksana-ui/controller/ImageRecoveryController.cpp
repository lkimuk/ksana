#include "controller/ImageRecoveryController.h"

#include "service/UiPaths.h"

#include <ksana/ksana.h>

#include <QDir>
#include <QtConcurrent>

#include <sqlite3.h>

#include <array>
#include <cctype>
#include <charconv>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

namespace {

class sqlite_handle {
public:
    explicit sqlite_handle(const QString& path)
    {
        if (sqlite3_open_v2(path.toUtf8().constData(), &db_, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
            const QString message = db_ ? QString::fromUtf8(sqlite3_errmsg(db_)) : QStringLiteral("unknown error");
            throw std::runtime_error(("failed to open sqlite: " + message).toStdString());
        }
    }

    ~sqlite_handle()
    {
        if (db_) {
            sqlite3_close(db_);
        }
    }

    sqlite_handle(const sqlite_handle&) = delete;
    sqlite_handle& operator=(const sqlite_handle&) = delete;

    [[nodiscard]] sqlite3* get() const noexcept { return db_; }

private:
    sqlite3* db_ = nullptr;
};

std::optional<std::vector<std::byte>> parse_hex_or_ascii_key(const QString& value)
{
    const auto trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
        return std::nullopt;
    }
    const auto utf8 = trimmed.toUtf8();
    if (utf8.size() == 16) {
        std::vector<std::byte> bytes;
        bytes.reserve(16);
        for (const char ch : utf8) {
            bytes.push_back(static_cast<std::byte>(static_cast<unsigned char>(ch)));
        }
        return bytes;
    }
    if (utf8.size() != 32) {
        return std::nullopt;
    }
    std::vector<std::byte> bytes;
    bytes.reserve(16);
    for (int index = 0; index < utf8.size(); index += 2) {
        const std::array<char, 2> pair{utf8[index], utf8[index + 1]};
        unsigned int value = 0;
        const auto* begin = pair.data();
        const auto* end = pair.data() + pair.size();
        const auto [ptr, ec] = std::from_chars(begin, end, value, 16);
        if (ec != std::errc{} || ptr != end) {
            return std::nullopt;
        }
        bytes.push_back(static_cast<std::byte>(value));
    }
    return bytes;
}

std::vector<ksana::core::image_message_resource> load_image_messages(const QString& path)
{
    sqlite_handle db(path);
    constexpr const char* sql =
        "select i.message_local_id, coalesce(s.user_name,''), i.packed_info "
        "from MessageResourceInfo i "
        "left join SenderName2Id s on s.rowid = i.sender_id "
        "where length(i.packed_info) > 0;";
    sqlite3_stmt* rawStatement = nullptr;
    if (sqlite3_prepare_v2(db.get(), sql, -1, &rawStatement, nullptr) != SQLITE_OK) {
        throw std::runtime_error("failed to prepare message resource query");
    }
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement(rawStatement, sqlite3_finalize);

    std::vector<ksana::core::image_message_resource> messages;
    while (sqlite3_step(statement.get()) == SQLITE_ROW) {
        ksana::core::image_message_resource message;
        message.message_local_id = sqlite3_column_int64(statement.get(), 0);
        const auto* username = reinterpret_cast<const char*>(sqlite3_column_text(statement.get(), 1));
        if (username) {
            message.username = username;
        }
        const auto* blob = static_cast<const std::byte*>(sqlite3_column_blob(statement.get(), 2));
        const int blobSize = sqlite3_column_bytes(statement.get(), 2);
        if (blob && blobSize > 0) {
            message.packed_info.assign(blob, blob + blobSize);
            messages.push_back(std::move(message));
        }
    }
    return messages;
}

ImageRecoveryController::Result recover_images_worker(ImageRecoveryController::Request request)
{
    ImageRecoveryController::Result result;
    if (request.messageResourceDbPath.trimmed().isEmpty()
        || request.attachRoot.trimmed().isEmpty()
        || request.outputDir.trimmed().isEmpty()) {
        result.status = QStringLiteral("Choose message_resource sqlite, attach root and output directory");
        return result;
    }

    try {
        const auto messages = load_image_messages(request.messageResourceDbPath);
        result.messageCount = static_cast<int>(messages.size());

        ksana::core::image_recovery_options options;
        options.attach_root = ksana::ui::qStringToPath(request.attachRoot);
        options.output_dir = ksana::ui::qStringToPath(request.outputDir);
        options.auto_find_v2_aes_key = request.autoFindV2Key;
        if (!request.v2AesKey.trimmed().isEmpty()) {
            auto key = parse_hex_or_ascii_key(request.v2AesKey);
            if (!key) {
                result.status = QStringLiteral("Invalid V2 AES key; expected 16 ascii or 32 hex chars");
                return result;
            }
            options.v2_aes_key = std::move(*key);
        }

        const auto recoveries = ksana::core::recover_images(messages, options);
        for (const auto& recovery : recoveries) {
            if (recovery.resource) {
                ++result.foundCount;
            }
            if (recovery.decrypted) {
                ++result.decryptedCount;
            }
            ImageRecoveryListEntry entry;
            entry.localId = QString::number(recovery.message_local_id);
            entry.username = QString::fromStdString(recovery.username);
            entry.md5 = QString::fromStdString(recovery.image_md5);
            if (recovery.resource) {
                entry.resourcePath = ksana::ui::pathToQString(recovery.resource->path);
            }
            if (recovery.decrypted) {
                entry.outputPath = ksana::ui::pathToQString(recovery.decrypted->output_path);
            }
            entry.error = QString::fromStdString(recovery.error);
            entry.status = recovery.decrypted ? QStringLiteral("decrypted")
                : recovery.resource          ? QStringLiteral("located")
                                             : QStringLiteral("missing");
            result.entries.push_back(std::move(entry));
        }
        result.status = QStringLiteral("Messages: %1, found: %2, decrypted: %3")
            .arg(result.messageCount)
            .arg(result.foundCount)
            .arg(result.decryptedCount);
    }
    catch (const std::exception& error) {
        result.status = QStringLiteral("Image recovery failed: ") + QString::fromUtf8(error.what());
    }
    return result;
}

} // namespace

ImageRecoveryController::ImageRecoveryController(QObject* parent)
    : QObject(parent)
    , outputDir_(ksana::ui::defaultWorkspacePath(QStringLiteral("images")))
{
}

ImageRecoveryController::~ImageRecoveryController()
{
    if (watcher_) {
        watcher_->cancel();
        watcher_->waitForFinished();
    }
}

ImageRecoveryListModel* ImageRecoveryController::resultModel() { return &resultModel_; }
bool ImageRecoveryController::busy() const noexcept { return busy_; }
QString ImageRecoveryController::messageResourceDbPath() const { return messageResourceDbPath_; }
QString ImageRecoveryController::attachRoot() const { return attachRoot_; }
QString ImageRecoveryController::outputDir() const { return outputDir_; }
QString ImageRecoveryController::v2AesKey() const { return v2AesKey_; }
bool ImageRecoveryController::autoFindV2Key() const noexcept { return autoFindV2Key_; }
int ImageRecoveryController::messageCount() const noexcept { return messageCount_; }
int ImageRecoveryController::foundCount() const noexcept { return foundCount_; }
int ImageRecoveryController::decryptedCount() const noexcept { return decryptedCount_; }
QString ImageRecoveryController::status() const { return status_; }

void ImageRecoveryController::setMessageResourceDbPath(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (messageResourceDbPath_ == normalized) {
        return;
    }
    messageResourceDbPath_ = normalized;
    emit optionsChanged();
}

void ImageRecoveryController::setAttachRoot(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (attachRoot_ == normalized) {
        return;
    }
    attachRoot_ = normalized;
    emit optionsChanged();
}

void ImageRecoveryController::setOutputDir(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (outputDir_ == normalized) {
        return;
    }
    outputDir_ = normalized;
    emit optionsChanged();
}

void ImageRecoveryController::setV2AesKey(const QString& value)
{
    if (v2AesKey_ == value) {
        return;
    }
    v2AesKey_ = value;
    emit optionsChanged();
}

void ImageRecoveryController::setAutoFindV2Key(bool value)
{
    if (autoFindV2Key_ == value) {
        return;
    }
    autoFindV2Key_ = value;
    emit optionsChanged();
}

void ImageRecoveryController::recoverImages()
{
    if (busy_) {
        return;
    }
    setBusy(true);
    setStatus(QStringLiteral("Recovering images"));
    Request request{
        .messageResourceDbPath = messageResourceDbPath_,
        .attachRoot = attachRoot_,
        .outputDir = outputDir_,
        .v2AesKey = v2AesKey_,
        .autoFindV2Key = autoFindV2Key_,
    };
    watcher_ = new QFutureWatcher<Result>(this);
    connect(watcher_, &QFutureWatcher<Result>::finished, this, [this]() {
        auto result = watcher_->result();
        watcher_->deleteLater();
        watcher_ = nullptr;
        finish(std::move(result));
    });
    watcher_->setFuture(QtConcurrent::run(recover_images_worker, std::move(request)));
}

void ImageRecoveryController::clear()
{
    if (busy_) {
        return;
    }
    resultModel_.clear();
    messageCount_ = 0;
    foundCount_ = 0;
    decryptedCount_ = 0;
    setStatus(QStringLiteral("Ready"));
    emit summaryChanged();
}

void ImageRecoveryController::setBusy(bool value)
{
    if (busy_ == value) {
        return;
    }
    busy_ = value;
    emit busyChanged();
}

void ImageRecoveryController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void ImageRecoveryController::finish(Result result)
{
    setBusy(false);
    messageCount_ = result.messageCount;
    foundCount_ = result.foundCount;
    decryptedCount_ = result.decryptedCount;
    resultModel_.setEntries(std::move(result.entries));
    setStatus(std::move(result.status));
    emit summaryChanged();
}
