#include "controller/DecryptionController.h"

#include "service/UiPaths.h"
#include "service/WorkflowRoles.h"

#include <ksana/ksana.h>

#include <QDir>
#include <QtConcurrent>

#include <filesystem>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

struct decryption_target {
    std::filesystem::path source;
    std::filesystem::path working;
    std::filesystem::path output;
};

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

DecryptionController::Result run_decryption(DecryptionController::Request request)
{
    DecryptionController::Result result;
    const auto sourcePaths = to_paths(request.databasePaths);
    result.targetCount = static_cast<int>(sourcePaths.size());
    if (sourcePaths.empty()) {
        result.status = QStringLiteral("No databases selected");
        return result;
    }

    const QString outputDirText =
        request.outputDir.trimmed().isEmpty() ? ksana::ui::defaultWorkspacePath(QStringLiteral("sqlite"))
                                              : QDir::fromNativeSeparators(request.outputDir.trimmed());
    ensure_output_is_separate(outputDirText, sourcePaths);
    const auto outputDir = ksana::ui::qStringToPath(outputDirText);
    std::filesystem::create_directories(outputDir);

    std::vector<decryption_target> targets;
    targets.reserve(sourcePaths.size());
    std::vector<std::filesystem::path> workingPaths = sourcePaths;

    if (request.snapshotFirst) {
        const QString snapshotDirText = request.snapshotDir.trimmed().isEmpty()
            ? ksana::ui::defaultWorkspacePath(QStringLiteral("snapshot"))
            : QDir::fromNativeSeparators(request.snapshotDir.trimmed());
        ensure_output_is_separate(snapshotDirText, sourcePaths);
        const auto snapshotDir = ksana::ui::qStringToPath(snapshotDirText);
        const auto snapshotTargets =
            ksana::core::make_database_snapshot_targets(sourcePaths, snapshotDir);
        const auto snapshotArtifacts = ksana::core::create_database_snapshots(snapshotTargets);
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

    for (std::size_t index = 0; index < sourcePaths.size(); ++index) {
        targets.push_back({
            .source = sourcePaths[index],
            .working = workingPaths[index],
            .output = outputDir / ksana::ui::qStringToPath(indexed_output_name(index, sourcePaths[index])),
        });
    }

    std::vector<ksana::key_candidate> candidates;
    std::set<std::filesystem::path> coveredPaths;
    const bool canUseCache = request.useKeyCache && !request.keyCachePath.trimmed().isEmpty();
    if (canUseCache) {
        const ksana::core::key_cache_store cache(ksana::ui::qStringToPath(request.keyCachePath));
        const auto cached = ksana::core::validate_cached_keys(workingPaths, cache.load());
        candidates.insert(candidates.end(), cached.candidates.begin(), cached.candidates.end());
        coveredPaths = cached.covered_paths;
        result.artifacts.push_back(artifact(QStringLiteral("key-cache"),
            QDir::fromNativeSeparators(request.keyCachePath),
            QStringLiteral("validated cached candidates: %1").arg(cached.candidates.size()),
            QStringLiteral("critical")));
    }

    const auto missing = ksana::core::database_paths_missing_cached_keys(workingPaths, coveredPaths);
    if (!missing.empty()) {
        if (request.noScan) {
            result.status = QStringLiteral("Cache misses %1 database(s); process scan disabled")
                .arg(missing.size());
            return result;
        }
        const auto scanned = ksana::core::find_keys_for_databases(missing);
        candidates.insert(candidates.end(), scanned.begin(), scanned.end());
        result.artifacts.push_back(artifact(QStringLiteral("process-scan"),
            QStringLiteral("Weixin.exe; WeChat.exe; WeChatAppEx.exe"),
            QStringLiteral("verified candidates: %1").arg(scanned.size()),
            QStringLiteral("sensitive")));
    }

    if (candidates.empty()) {
        result.status = QStringLiteral("No verified key candidates found");
        return result;
    }

    if (request.saveKeyCache && canUseCache) {
        ksana::core::key_cache_store(ksana::ui::qStringToPath(request.keyCachePath))
            .save(workingPaths, candidates);
        result.artifacts.push_back(artifact(QStringLiteral("key-cache"),
            QDir::fromNativeSeparators(request.keyCachePath),
            QStringLiteral("saved verified candidates"),
            QStringLiteral("critical")));
    }

    for (const auto& target : targets) {
        bool decrypted = false;
        for (const auto& candidate : candidates) {
            if (!ksana::core::validate_key(target.working, candidate)) {
                continue;
            }
            const auto wal = ksana::core::decrypt_database_with_wal(
                target.working, target.output, candidate);
            ++result.decryptedCount;
            decrypted = true;
            result.artifacts.push_back(artifact(QStringLiteral("sqlite"),
                ksana::ui::pathToQString(target.output),
                wal_summary(wal),
                QStringLiteral("critical")));
            break;
        }
        if (!decrypted) {
            result.artifacts.push_back(artifact(QStringLiteral("failed"),
                ksana::ui::pathToQString(target.source),
                QStringLiteral("no candidate validated"),
                QStringLiteral("high")));
        }
    }

    result.status = QStringLiteral("Decrypted %1 of %2 database(s)")
        .arg(result.decryptedCount)
        .arg(result.targetCount);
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
bool DecryptionController::snapshotFirst() const noexcept { return snapshotFirst_; }
bool DecryptionController::useKeyCache() const noexcept { return useKeyCache_; }
bool DecryptionController::saveKeyCache() const noexcept { return saveKeyCache_; }
bool DecryptionController::noScan() const noexcept { return noScan_; }
QString DecryptionController::outputDir() const { return outputDir_; }
QString DecryptionController::snapshotDir() const { return snapshotDir_; }
QString DecryptionController::keyCachePath() const { return keyCachePath_; }
QString DecryptionController::status() const { return status_; }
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
    emit optionsChanged();
}

void DecryptionController::decryptDatabases(const QStringList& databasePaths)
{
    if (busy_) {
        return;
    }
    artifactModel_.clear();
    targetCount_ = databasePaths.size();
    decryptedCount_ = 0;
    emit summaryChanged();
    setBusy(true);
    setStatus(QStringLiteral("Preparing decryption"));

    Request request{
        .databasePaths = databasePaths,
        .outputDir = outputDir_,
        .snapshotDir = snapshotDir_,
        .keyCachePath = keyCachePath_,
        .snapshotFirst = snapshotFirst_,
        .useKeyCache = useKeyCache_,
        .saveKeyCache = saveKeyCache_,
        .noScan = noScan_,
    };

    watcher_ = new QFutureWatcher<Result>(this);
    connect(watcher_, &QFutureWatcher<Result>::finished, this, [this]() {
        auto result = watcher_->result();
        watcher_->deleteLater();
        watcher_ = nullptr;
        finish(std::move(result));
    });
    watcher_->setFuture(QtConcurrent::run(run_decryption, std::move(request)));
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
    for (int row = 0; row < artifactModel_.rowCount(); ++row) {
        const auto index = artifactModel_.index(row, 0);
        if (artifactModel_.data(index, ArtifactListModel::KindRole).toString() != QStringLiteral("sqlite")) {
            continue;
        }
        const auto path = artifactModel_.data(index, ArtifactListModel::PathRole).toString();
        if (ksana::ui::fileNameMatchesWorkflowRole(ksana::ui::fileNameFromPath(path), role)) {
            return path;
        }
    }
    return {};
}

void DecryptionController::clear()
{
    if (busy_) {
        return;
    }
    artifactModel_.clear();
    targetCount_ = 0;
    decryptedCount_ = 0;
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

void DecryptionController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void DecryptionController::finish(Result result)
{
    setBusy(false);
    targetCount_ = result.targetCount;
    decryptedCount_ = result.decryptedCount;
    artifactModel_.setEntries(std::move(result.artifacts));
    setStatus(result.status);
    emit summaryChanged();
}
