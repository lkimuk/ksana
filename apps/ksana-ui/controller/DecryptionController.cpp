#include "controller/DecryptionController.h"

#include "service/UiPaths.h"
#include "service/WorkflowRoles.h"

#include <ksana/ksana.h>

#include <QDir>
#include <QMetaObject>
#include <QPointer>
#include <QtConcurrent>

#include <cstddef>
#include <filesystem>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

ArtifactListEntry artifact(QString kind, QString path, QString detail, QString level)
{
    return {
        .kind = std::move(kind),
        .path = std::move(path),
        .detail = std::move(detail),
        .level = std::move(level),
    };
}

QString wal_summary(const ksana::core::database_wal_merge_result& result)
{
    if (!result.wal_found) {
        return QStringLiteral("main database only");
    }
    if (result.wal_applied) {
        return QStringLiteral("wal frames %1, transactions %2")
            .arg(result.frames_applied)
            .arg(result.transactions_applied);
    }
    if (result.wal_rolled_back) {
        return QStringLiteral("wal rolled back after quick_check");
    }
    if (result.wal_skipped) {
        return QStringLiteral("wal skipped after validation");
    }
    return QStringLiteral("wal found; no committed frames");
}

std::vector<std::filesystem::path> to_paths(const QStringList& values)
{
    std::vector<std::filesystem::path> paths;
    paths.reserve(static_cast<std::size_t>(values.size()));
    for (const auto& value : values) {
        if (!value.trimmed().isEmpty()) {
            paths.push_back(ksana::ui::qStringToPath(value));
        }
    }
    return paths;
}

void ensure_output_is_separate(
    const QString& outputDir, const std::vector<std::filesystem::path>& sourcePaths)
{
    for (const auto& source : sourcePaths) {
        const auto sourceDir = ksana::ui::pathToQString(source.parent_path());
        if (ksana::ui::isPathInsideDirectory(outputDir, sourceDir)) {
            throw std::runtime_error("output directory must not be inside a source database directory");
        }
    }
}

QString indexed_output_name(std::size_t index, const std::filesystem::path& source)
{
    return QStringLiteral("%1_%2.sqlite")
        .arg(static_cast<qulonglong>(index + 1), 3, 10, QLatin1Char('0'))
        .arg(ksana::ui::pathToQString(source.filename()));
}

int artifact_role_score(const QString& fileName, const QString& role)
{
    if (!ksana::ui::fileNameMatchesWorkflowRole(fileName, role)) {
        return std::numeric_limits<int>::min();
    }

    const auto normalizedRole = role.trimmed().toLower();
    const auto normalizedFileName = fileName.toLower();
    int score = 10;

    if (normalizedRole == QStringLiteral("message")) {
        if (normalizedFileName.contains(QStringLiteral("message_"))) {
            score += 20;
        }
        if (normalizedFileName.contains(QStringLiteral("message_0"))) {
            score += 10;
        }
        if (normalizedFileName.contains(QStringLiteral("biz_message"))) {
            score -= 30;
        }
        if (normalizedFileName.contains(QStringLiteral("message_fts"))
            || normalizedFileName.contains(QStringLiteral("fts"))) {
            score -= 100;
        }
    }
    else if (normalizedRole == QStringLiteral("contacts")
        && normalizedFileName.contains(QStringLiteral("contact.db"))) {
        score += 20;
    }
    else if (normalizedRole == QStringLiteral("head-images")
        && normalizedFileName.contains(QStringLiteral("head_image"))) {
        score += 20;
    }
    else if (normalizedRole == QStringLiteral("moments")
        && normalizedFileName.contains(QStringLiteral("sns.db"))) {
        score += 20;
    }

    return score;
}

DecryptionController::Result run_decryption(DecryptionController::Request request)
{
    const auto report = [&](const QString& status, const QString& detail = {}) {
        if (request.progress) {
            request.progress(status, detail);
        }
    };
    const auto cancelled = [&]() {
        return request.cancel != nullptr && request.cancel->is_requested();
    };

    DecryptionController::Result result;
    const auto sourcePaths = to_paths(request.databasePaths);
    result.targetCount = static_cast<int>(sourcePaths.size());
    if (sourcePaths.empty()) {
        result.status = QStringLiteral("No databases selected");
        result.keyStatus = QStringLiteral("No targets");
        return result;
    }

    const auto mark_cancelled = [&]() {
        result.outcome = QStringLiteral("cancelled");
        result.status = QStringLiteral("Cancelled");
        result.keyStatus = QStringLiteral("Cancelled");
        result.keyDetail.clear();
        return result;
    };

    report(QStringLiteral("Preparing"), QStringLiteral("%1 database(s)").arg(sourcePaths.size()));

    const QString outputDirText =
        request.outputDir.trimmed().isEmpty() ? ksana::ui::defaultWorkspacePath(QStringLiteral("sqlite"))
                                              : QDir::fromNativeSeparators(request.outputDir.trimmed());
    ensure_output_is_separate(outputDirText, sourcePaths);
    const auto outputDir = ksana::ui::qStringToPath(outputDirText);
    std::filesystem::create_directories(outputDir);

    std::vector<ksana::core::database_decrypt_target> targets;
    targets.reserve(sourcePaths.size());
    std::vector<std::filesystem::path> workingPaths = sourcePaths;

    if (request.snapshotFirst) {
        report(QStringLiteral("Snapshotting"), QStringLiteral("creating offline database copies"));
        const QString snapshotDirText = request.snapshotDir.trimmed().isEmpty()
            ? ksana::ui::defaultWorkspacePath(QStringLiteral("snapshot"))
            : QDir::fromNativeSeparators(request.snapshotDir.trimmed());
        ensure_output_is_separate(snapshotDirText, sourcePaths);
        const auto snapshotDir = ksana::ui::qStringToPath(snapshotDirText);
        const auto snapshotTargets =
            ksana::core::make_database_snapshot_targets(sourcePaths, snapshotDir);
        ksana::core::database_snapshot_copy_options snapshotOptions;
        snapshotOptions.max_workers = 0;
        snapshotOptions.cancel = request.cancel.get();
        std::vector<ksana::core::database_snapshot_artifact> snapshotArtifacts;
        try {
            snapshotArtifacts = ksana::core::create_database_snapshots(snapshotTargets, snapshotOptions);
        }
        catch (const ksana::core::operation_cancelled&) {
            return mark_cancelled();
        }
        for (const auto& item : snapshotArtifacts) {
            const auto level = item.type == ksana::core::database_snapshot_artifact_type::database
                ? QStringLiteral("medium-high")
                : QStringLiteral("high");
            result.artifacts.push_back(artifact(QStringLiteral("snapshot"),
                ksana::ui::pathToQString(item.path),
                QStringLiteral("offline copy"),
                level));
        }
        workingPaths.clear();
        workingPaths.reserve(snapshotTargets.size());
        for (const auto& target : snapshotTargets) {
            workingPaths.push_back(target.snapshot_path);
        }
    }
    if (cancelled()) {
        return mark_cancelled();
    }

    for (std::size_t index = 0; index < sourcePaths.size(); ++index) {
        targets.push_back({
            .encrypted_db_path = workingPaths[index],
            .output_db_path = outputDir / ksana::ui::qStringToPath(indexed_output_name(index, sourcePaths[index])),
        });
    }

    std::vector<ksana::key_candidate> candidates;
    std::set<std::filesystem::path> coveredPaths;
    const bool canUseCache = request.useKeyCache && !request.keyCachePath.trimmed().isEmpty();
    if (canUseCache) {
        report(QStringLiteral("Checking key cache"), QDir::fromNativeSeparators(request.keyCachePath));
        const ksana::core::key_cache_store cache(ksana::ui::qStringToPath(request.keyCachePath));
        const auto cached = ksana::core::validate_cached_keys(workingPaths, cache.load());
        candidates.insert(candidates.end(), cached.candidates.begin(), cached.candidates.end());
        coveredPaths = cached.covered_paths;
        result.cachedKeyCount = static_cast<int>(cached.candidates.size());
        result.artifacts.push_back(artifact(QStringLiteral("key-cache"),
            QDir::fromNativeSeparators(request.keyCachePath),
            QStringLiteral("validated cached candidates: %1").arg(cached.candidates.size()),
            QStringLiteral("critical")));
        report(QStringLiteral("Key cache checked"),
            QStringLiteral("%1 cached key(s) verified").arg(cached.candidates.size()));
    }
    else {
        report(QStringLiteral("Key cache skipped"), QStringLiteral("cache option disabled"));
    }
    if (cancelled()) {
        return mark_cancelled();
    }

    const auto missing = ksana::core::database_paths_missing_cached_keys(workingPaths, coveredPaths);
    result.cacheMissCount = static_cast<int>(missing.size());
    if (!missing.empty()) {
        if (request.noScan) {
            result.outcome = QStringLiteral("cacheMiss");
            result.status = QStringLiteral("Cache misses %1 database(s); process scan disabled")
                .arg(missing.size());
            result.keyStatus = QStringLiteral("Cache miss");
            result.keyDetail = QStringLiteral("%1 database(s) still need key scan").arg(missing.size());
            return result;
        }
        report(QStringLiteral("Scanning Weixin memory"),
            QStringLiteral("%1 cache miss(es); looking for codec context keys").arg(missing.size()));
        const auto scanned = ksana::core::find_keys_for_databases(missing);
        candidates.insert(candidates.end(), scanned.begin(), scanned.end());
        result.scannedKeyCount = static_cast<int>(scanned.size());
        result.artifacts.push_back(artifact(QStringLiteral("process-scan"),
            QStringLiteral("Weixin.exe; WeChat.exe; WeChatAppEx.exe"),
            QStringLiteral("verified candidates: %1").arg(scanned.size()),
            QStringLiteral("sensitive")));
        report(QStringLiteral("Process scan complete"),
            QStringLiteral("%1 scanned key(s) verified").arg(scanned.size()));
    }
    if (cancelled()) {
        return mark_cancelled();
    }

    if (candidates.empty()) {
        result.outcome = QStringLiteral("unverified");
        result.status = QStringLiteral("No verified key candidates found");
        result.keyStatus = QStringLiteral("No verified keys");
        result.keyDetail = QStringLiteral("cache keys: %1, scanned keys: %2, cache misses: %3")
            .arg(result.cachedKeyCount)
            .arg(result.scannedKeyCount)
            .arg(result.cacheMissCount);
        return result;
    }

    if (request.saveKeyCache && canUseCache) {
        report(QStringLiteral("Saving key cache"),
            QStringLiteral("%1 verified candidate(s)").arg(candidates.size()));
        ksana::core::key_cache_store(ksana::ui::qStringToPath(request.keyCachePath))
            .save(workingPaths, candidates);
        result.artifacts.push_back(artifact(QStringLiteral("key-cache"),
            QDir::fromNativeSeparators(request.keyCachePath),
            QStringLiteral("saved verified candidates"),
            QStringLiteral("critical")));
    }

    report(QStringLiteral("Decrypting databases"),
        QStringLiteral("%1 verified candidate(s) available").arg(candidates.size()));
    ksana::core::database_decrypt_batch_options batchOptions;
    batchOptions.max_workers = 0;
    batchOptions.cancel = request.cancel.get();
    batchOptions.on_progress = request.pageProgress;
    const auto batch = ksana::core::decrypt_database_batch(targets, candidates, batchOptions);
    for (std::size_t index = 0; index < targets.size(); ++index) {
        const auto& outcome = batch.targets[index];
        if (outcome.state == ksana::core::database_decrypt_state::decrypted) {
            ++result.decryptedCount;
            result.artifacts.push_back(artifact(QStringLiteral("sqlite"),
                ksana::ui::pathToQString(targets[index].output_db_path),
                wal_summary(outcome.wal),
                QStringLiteral("critical")));
        }
        else if (outcome.state != ksana::core::database_decrypt_state::not_processed) {
            const auto reason = [&]() -> QString {
                switch (outcome.failure) {
                case ksana::core::database_decrypt_failure::no_valid_key:
                    return QStringLiteral("no candidate validated");
                case ksana::core::database_decrypt_failure::output_in_use:
                    return QStringLiteral("output in use");
                case ksana::core::database_decrypt_failure::input_invalid:
                    return QStringLiteral("input unreadable");
                case ksana::core::database_decrypt_failure::verification_failed:
                    return QStringLiteral("verification failed");
                case ksana::core::database_decrypt_failure::write_failed:
                    return QStringLiteral("write failed");
                case ksana::core::database_decrypt_failure::processing_failed:
                case ksana::core::database_decrypt_failure::none:
                    return QStringLiteral("processing failed");
                }
                return QStringLiteral("processing failed");
            }();
            result.artifacts.push_back(artifact(QStringLiteral("failed"),
                ksana::ui::pathToQString(sourcePaths[index]),
                reason,
                QStringLiteral("high")));
        }
    }
    if (batch.cancelled) {
        result.outcome = QStringLiteral("cancelled");
        result.status = QStringLiteral("Cancelled after %1 of %2 database(s)")
            .arg(result.decryptedCount)
            .arg(result.targetCount);
        result.keyStatus = QStringLiteral("Cancelled");
        result.keyDetail = QStringLiteral("cache: %1, scanned: %2, cache misses: %3")
            .arg(result.cachedKeyCount)
            .arg(result.scannedKeyCount)
            .arg(result.cacheMissCount);
        return result;
    }

    result.status = QStringLiteral("Decrypted %1 of %2 database(s)")
        .arg(result.decryptedCount)
        .arg(result.targetCount);
    result.keyStatus = result.scannedKeyCount > 0
        ? QStringLiteral("Verified keys from cache and scan")
        : QStringLiteral("Verified keys from cache");
    if (result.cachedKeyCount == 0 && result.scannedKeyCount > 0) {
        result.keyStatus = QStringLiteral("Verified keys from process scan");
    }
    result.keyDetail = QStringLiteral("cache: %1, scanned: %2, cache misses: %3")
        .arg(result.cachedKeyCount)
        .arg(result.scannedKeyCount)
        .arg(result.cacheMissCount);
    return result;
}

} // namespace

DecryptionController::DecryptionController(QObject* parent)
    : QObject(parent)
    , outputDir_(ksana::ui::defaultWorkspacePath(QStringLiteral("sqlite")))
    , snapshotDir_(ksana::ui::defaultWorkspacePath(QStringLiteral("snapshot")))
    , keyCachePath_(ksana::ui::defaultWorkspacePath(QStringLiteral("ksana_key_cache.txt")))
    , status_(QStringLiteral("Ready"))
{
}

DecryptionController::~DecryptionController()
{
    if (cancel_) {
        cancel_->request();
    }
    if (watcher_) {
        watcher_->cancel();
        watcher_->waitForFinished();
    }
}

ArtifactListModel* DecryptionController::artifactModel()
{
    return &artifactModel_;
}

bool DecryptionController::busy() const noexcept { return busy_; }
bool DecryptionController::cancelling() const noexcept { return cancelling_; }
bool DecryptionController::snapshotFirst() const noexcept { return snapshotFirst_; }
bool DecryptionController::useKeyCache() const noexcept { return useKeyCache_; }
bool DecryptionController::saveKeyCache() const noexcept { return saveKeyCache_; }
bool DecryptionController::noScan() const noexcept { return noScan_; }
QString DecryptionController::outputDir() const { return outputDir_; }

void DecryptionController::setAccountSubdirectory(const QString& subdirectory)
{
    accountSubdirectory_ = subdirectory;
    refreshKeyCacheEntryCount();
    emit optionsChanged();
}

QString DecryptionController::accountOutputDir() const
{
    return ksana::ui::accountDirectory(outputDir_, QStringLiteral("sqlite"), accountSubdirectory_);
}

QString DecryptionController::snapshotDir() const { return snapshotDir_; }
QString DecryptionController::keyCachePath() const { return keyCachePath_; }
QString DecryptionController::status() const { return status_; }
QString DecryptionController::keyStatus() const { return keyStatus_; }
QString DecryptionController::keyDetail() const { return keyDetail_; }
int DecryptionController::keyCacheEntryCount() const noexcept { return keyCacheEntryCount_; }
int DecryptionController::cachedKeyCount() const noexcept { return cachedKeyCount_; }
int DecryptionController::scannedKeyCount() const noexcept { return scannedKeyCount_; }
int DecryptionController::cacheMissCount() const noexcept { return cacheMissCount_; }
int DecryptionController::targetCount() const noexcept { return targetCount_; }
int DecryptionController::decryptedCount() const noexcept { return decryptedCount_; }

bool DecryptionController::hasDecryptedSqlites() const
{
    for (int row = 0; row < artifactModel_.rowCount(); ++row) {
        const auto index = artifactModel_.index(row, 0);
        if (artifactModel_.data(index, ArtifactListModel::KindRole).toString() == QStringLiteral("sqlite")) {
            return true;
        }
    }
    return false;
}

void DecryptionController::setSnapshotFirst(bool value)
{
    if (snapshotFirst_ == value) {
        return;
    }
    snapshotFirst_ = value;
    emit optionsChanged();
}

void DecryptionController::setUseKeyCache(bool value)
{
    if (useKeyCache_ == value) {
        return;
    }
    useKeyCache_ = value;
    emit optionsChanged();
}

void DecryptionController::setSaveKeyCache(bool value)
{
    if (saveKeyCache_ == value) {
        return;
    }
    saveKeyCache_ = value;
    emit optionsChanged();
}

void DecryptionController::setNoScan(bool value)
{
    if (noScan_ == value) {
        return;
    }
    noScan_ = value;
    emit optionsChanged();
}

void DecryptionController::setOutputDir(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (outputDir_ == normalized) {
        return;
    }
    outputDir_ = normalized;
    emit optionsChanged();
}

void DecryptionController::setSnapshotDir(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (snapshotDir_ == normalized) {
        return;
    }
    snapshotDir_ = normalized;
    emit optionsChanged();
}

void DecryptionController::setKeyCachePath(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (keyCachePath_ == normalized) {
        return;
    }
    keyCachePath_ = normalized;
    refreshKeyCacheEntryCount();
    emit optionsChanged();
}

void DecryptionController::decryptDatabases(const QStringList& databasePaths)
{
    if (busy_ || accountSubdirectory_.isEmpty() || databasePaths.isEmpty()) {
        return;
    }
    artifactModel_.clear();
    targetCount_ = databasePaths.size();
    decryptedCount_ = 0;
    cachedKeyCount_ = 0;
    scannedKeyCount_ = 0;
    cacheMissCount_ = 0;
    refreshKeyCacheEntryCount();
    cancel_ = std::make_shared<ksana::core::cancellation_token>();
    pageProgress_ = std::make_shared<PageProgress>();
    keyStatus_ = QStringLiteral("Starting");
    keyDetail_ = QStringLiteral("waiting to check key cache");
    emit keyStatusChanged();
    emit summaryChanged();
    setCancelling(false);
    setStatus(QStringLiteral("Preparing decryption"));
    setBusy(true);
    emit taskStarted(targetCount_);
    emit taskProgress(0, 0);

    QPointer<DecryptionController> self(this);

    Request request{
        .databasePaths = databasePaths,
        .outputDir = accountOutputDir(),
        .snapshotDir = ksana::ui::accountDirectory(snapshotDir_, QStringLiteral("snapshot"), accountSubdirectory_),
        .keyCachePath = keyCachePath_,
        .snapshotFirst = snapshotFirst_,
        .useKeyCache = useKeyCache_,
        .saveKeyCache = saveKeyCache_,
        .noScan = noScan_,
        .cancel = cancel_,
        .progress = [self, run = cancel_](QString status, QString detail) {
            QMetaObject::invokeMethod(qApp, [self, run, status = std::move(status), detail = std::move(detail)]() mutable {
                if (!self || self->cancel_ != run || self->cancelling()) {
                    return;
                }
                self->setKeyProgress(std::move(status), std::move(detail));
            }, Qt::QueuedConnection);
        },
        .pageProgress = [self, latest = pageProgress_](quint64 completedPages, quint64 totalPages) {
            // Progress fires once per I/O buffer; coalesce to at most one
            // queued UI update and always deliver the latest counts.
            latest->completed.store(completedPages);
            latest->total.store(totalPages);
            if (latest->queued.exchange(true)) {
                return;
            }
            QMetaObject::invokeMethod(qApp, [self, latest]() {
                latest->queued.store(false);
                if (!self || self->cancelling() || latest != self->pageProgress_) {
                    return;
                }
                emit self->taskProgress(latest->completed.load(), latest->total.load());
            }, Qt::QueuedConnection);
        },
    };

    watcher_ = new QFutureWatcher<Result>(this);
    connect(watcher_, &QFutureWatcher<Result>::finished, this, [this]() {
        auto* completed = watcher_;
        watcher_ = nullptr;
        completed->deleteLater();
        Result result;
        try {
            result = completed->result();
        }
        catch (...) {
            // Exception text can contain local paths or sensitive data.
            result.targetCount = targetCount_;
            result.status = QStringLiteral("任务异常结束，未能取得处理结果");
            result.outcome = QStringLiteral("interrupted");
        }
        finish(std::move(result));
    });
    watcher_->setFuture(QtConcurrent::run(run_decryption, std::move(request)));
}

void DecryptionController::cancelDecryption()
{
    if (!busy_ || cancelling_) {
        return;
    }
    setCancelling(true);
    if (cancel_) {
        cancel_->request();
    }
    setKeyProgress(QStringLiteral("Cancelling"), QStringLiteral("stopping after the current step"));
    setStatus(QStringLiteral("Cancelling decryption"));
}

bool DecryptionController::loadExistingArtifacts(const QStringList& databasePaths)
{
    if (busy_) {
        return false;
    }

    const auto sourcePaths = to_paths(databasePaths);
    if (sourcePaths.empty()) {
        return false;
    }

    // Legacy flat outputs have no account identity. Never infer it from an index.
    if (accountSubdirectory_.isEmpty()) {
        return false;
    }
    const auto outputDir = ksana::ui::qStringToPath(accountOutputDir());

    QVector<ArtifactListEntry> artifacts;
    for (std::size_t index = 0; index < sourcePaths.size(); ++index) {
        const auto output = outputDir / ksana::ui::qStringToPath(indexed_output_name(index, sourcePaths[index]));
        std::error_code error;
        if (!std::filesystem::is_regular_file(output, error)) {
            continue;
        }
        artifacts.push_back(artifact(QStringLiteral("sqlite"),
            ksana::ui::pathToQString(output),
            QStringLiteral("existing decrypted sqlite"),
            QStringLiteral("critical")));
    }

    if (artifacts.empty()) {
        clear();
        return false;
    }

    artifactModel_.setEntries(std::move(artifacts));
    targetCount_ = static_cast<int>(sourcePaths.size());
    decryptedCount_ = artifactModel_.rowCount();
    cachedKeyCount_ = 0;
    scannedKeyCount_ = 0;
    cacheMissCount_ = 0;
    keyStatus_ = QStringLiteral("Reusing decrypted sqlite");
    keyDetail_ = QStringLiteral("found %1 existing sqlite artifact(s); key lookup and decryption skipped")
        .arg(decryptedCount_);
    setStatus(QStringLiteral("Loaded %1 existing decrypted sqlite artifact(s)").arg(decryptedCount_));
    emit keyStatusChanged();
    emit summaryChanged();
    return true;
}

QStringList DecryptionController::decryptedSqlitePaths() const
{
    QStringList paths;
    for (int row = 0; row < artifactModel_.rowCount(); ++row) {
        const auto index = artifactModel_.index(row, 0);
        if (artifactModel_.data(index, ArtifactListModel::KindRole).toString() == QStringLiteral("sqlite")) {
            paths.push_back(artifactModel_.data(index, ArtifactListModel::PathRole).toString());
        }
    }
    return paths;
}

QString DecryptionController::artifactPathForRole(const QString& role) const
{
    QString bestPath;
    int bestScore = std::numeric_limits<int>::min();
    for (int row = 0; row < artifactModel_.rowCount(); ++row) {
        const auto index = artifactModel_.index(row, 0);
        if (artifactModel_.data(index, ArtifactListModel::KindRole).toString() != QStringLiteral("sqlite")) {
            continue;
        }
        const auto path = artifactModel_.data(index, ArtifactListModel::PathRole).toString();
        const auto score = artifact_role_score(ksana::ui::fileNameFromPath(path), role);
        if (score > bestScore) {
            bestPath = path;
            bestScore = score;
        }
    }
    return bestScore == std::numeric_limits<int>::min() ? QString{} : bestPath;
}

void DecryptionController::clear()
{
    if (busy_) {
        return;
    }
    artifactModel_.clear();
    targetCount_ = 0;
    decryptedCount_ = 0;
    cachedKeyCount_ = 0;
    scannedKeyCount_ = 0;
    cacheMissCount_ = 0;
    setKeyProgress(QStringLiteral("Not started"), {});
    setStatus(QStringLiteral("Ready"));
    emit summaryChanged();
}

void DecryptionController::setBusy(bool value)
{
    if (busy_ == value) {
        return;
    }
    busy_ = value;
    emit busyChanged();
}

void DecryptionController::setCancelling(bool value)
{
    if (cancelling_ == value) {
        return;
    }
    cancelling_ = value;
    emit cancellingChanged();
}

void DecryptionController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void DecryptionController::setKeyProgress(QString status, QString detail)
{
    keyStatus_ = std::move(status);
    keyDetail_ = std::move(detail);
    emit keyStatusChanged();
}

void DecryptionController::refreshKeyCacheEntryCount()
{
    int count = 0;
    if (!keyCachePath_.trimmed().isEmpty()) {
        try {
            const ksana::core::key_cache_store cache(ksana::ui::qStringToPath(keyCachePath_));
            count = static_cast<int>(cache.load().size());
        }
        catch (const std::exception&) {
            count = 0;
        }
    }
    if (keyCacheEntryCount_ == count) {
        return;
    }
    keyCacheEntryCount_ = count;
    emit keyStatusChanged();
}

void DecryptionController::finish(Result result)
{
    targetCount_ = result.targetCount;
    decryptedCount_ = result.decryptedCount;
    cachedKeyCount_ = result.cachedKeyCount;
    scannedKeyCount_ = result.scannedKeyCount;
    cacheMissCount_ = result.cacheMissCount;
    keyStatus_ = result.keyStatus.isEmpty() ? result.status : result.keyStatus;
    keyDetail_ = std::move(result.keyDetail);
    artifactModel_.setEntries(std::move(result.artifacts));
    refreshKeyCacheEntryCount();
    setStatus(result.status);
    cancel_.reset();
    pageProgress_.reset();
    setCancelling(false);
    setBusy(false);
    emit keyStatusChanged();
    emit summaryChanged();
    emit taskFinished(decryptedCount_, result.outcome);
}
