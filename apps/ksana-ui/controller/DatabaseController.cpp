#include "controller/DatabaseController.h"

#include "service/UiPaths.h"
#include "service/WorkflowRoles.h"

#include <ksana/ksana.h>

#include <QDebug>
#include <QDir>
#include <QtConcurrent>

#include <cstddef>
#include <utility>

namespace {

std::size_t database_count(const std::vector<ksana::core::database_group>& groups)
{
    std::size_t total = 0;
    for (const auto& group : groups) {
        for (const auto& [_, paths] : group.databases_by_storage) {
            total += paths.size();
        }
    }
    return total;
}

DatabaseController::DiscoveryResult discover_databases_worker(QString rootPath)
{
    DatabaseController::DiscoveryResult result;
    try {
        std::vector<ksana::core::database_group> groups;
        if (rootPath.trimmed().isEmpty()) {
            groups = ksana::core::discover_databases();
            result.rootPath = ksana::ui::pathToQString(ksana::core::default_xwechat_files_root());
        }
        else {
            const auto normalizedRoot = QDir::fromNativeSeparators(rootPath.trimmed());
            result.rootPath = normalizedRoot;
            groups = ksana::core::discover_databases(ksana::ui::qStringToPath(normalizedRoot));
        }

        result.accountCount = static_cast<int>(groups.size());
        result.entries.reserve(static_cast<qsizetype>(database_count(groups)));
        for (const auto& group : groups) {
            const auto accountRoot = ksana::ui::pathToQString(group.account_root);
            const auto accountId = QString::fromStdString(group.account_id);
            for (const auto& [storageName, paths] : group.databases_by_storage) {
                for (const auto& dbPath : paths) {
                    DatabaseListEntry entry;
                    entry.accountId = accountId;
                    entry.storageName = QString::fromStdString(storageName);
                    entry.fileName = ksana::ui::pathToQString(dbPath.filename());
                    entry.path = ksana::ui::pathToQString(dbPath);
                    entry.accountRoot = accountRoot;
                    result.entries.push_back(std::move(entry));
                }
            }
        }
    }
    catch (const std::exception& error) {
        result.error = QString::fromUtf8(error.what());
    }
    return result;
}

} // namespace

DatabaseController::DatabaseController(QObject* parent)
    : QObject(parent)
{
    setStatus(QStringLiteral("Ready"));
}

DatabaseController::~DatabaseController()
{
    if (watcher_) {
        watcher_->cancel();
        watcher_->waitForFinished();
    }
}

DatabaseListModel* DatabaseController::databaseModel()
{
    return &databaseModel_;
}

bool DatabaseController::busy() const noexcept
{
    return busy_;
}

bool DatabaseController::hasDatabases() const noexcept
{
    return databaseModel_.rowCount() > 0;
}

int DatabaseController::accountCount() const noexcept
{
    return accountCount_;
}

int DatabaseController::databaseCount() const noexcept
{
    return databaseModel_.rowCount();
}

QString DatabaseController::rootPath() const
{
    return rootPath_;
}

QString DatabaseController::defaultRootPath() const
{
    return ksana::ui::pathToQString(ksana::core::default_xwechat_files_root());
}

QString DatabaseController::status() const
{
    return status_;
}

void DatabaseController::discoverDefault()
{
    startDiscovery({});
}

void DatabaseController::discoverFromRoot(const QString& rootPath)
{
    startDiscovery(rootPath);
}

void DatabaseController::discoverFromUrl(const QUrl& rootUrl)
{
    discoverFromRoot(ksana::ui::localPathFromUrl(rootUrl));
}

QStringList DatabaseController::databasePaths() const
{
    return databaseModel_.paths();
}

QStringList DatabaseController::databasePathsForStorage(const QString& storageName) const
{
    return databaseModel_.pathsForStorage(storageName);
}

QString DatabaseController::databasePathForRole(const QString& role) const
{
    const auto* entry = entryForRole(role);
    return entry ? entry->path : QString();
}

QString DatabaseController::attachRootForRole(const QString& role) const
{
    const auto* entry = entryForRole(role);
    if (!entry) {
        return {};
    }
    return QDir::fromNativeSeparators(QDir(entry->accountRoot).filePath(QStringLiteral("msg/attach")));
}

void DatabaseController::clear()
{
    if (busy_) {
        return;
    }
    accountCount_ = 0;
    rootPath_.clear();
    databaseModel_.clear();
    setStatus(QStringLiteral("Ready"));
    emit rootPathChanged();
    emit databasesChanged();
}

void DatabaseController::startDiscovery(QString rootPath)
{
    if (busy_) {
        return;
    }

    setBusy(true);
    setStatus(QStringLiteral("Discovering databases"));

    watcher_ = new QFutureWatcher<DiscoveryResult>(this);
    connect(watcher_, &QFutureWatcher<DiscoveryResult>::finished, this, [this]() {
        auto result = watcher_->result();
        watcher_->deleteLater();
        watcher_ = nullptr;
        finishDiscovery(std::move(result));
    });
    watcher_->setFuture(QtConcurrent::run(discover_databases_worker, std::move(rootPath)));
}

void DatabaseController::setBusy(bool busy)
{
    if (busy_ == busy) {
        return;
    }
    busy_ = busy;
    emit busyChanged();
}

void DatabaseController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void DatabaseController::finishDiscovery(DiscoveryResult result)
{
    setBusy(false);
    const auto entryCount = result.entries.size();
    rootPath_ = result.rootPath;
    accountCount_ = result.accountCount;
    databaseModel_.setEntries(std::move(result.entries));

    if (!result.error.isEmpty()) {
        setStatus(QStringLiteral("Discovery failed: ") + result.error);
    }
    else if (entryCount == 0) {
        setStatus(QStringLiteral("No databases found under %1").arg(result.rootPath));
    }
    else {
        setStatus(QStringLiteral("Discovered %1 databases in %2 accounts under %3")
                      .arg(entryCount)
                      .arg(result.accountCount)
                      .arg(result.rootPath));
    }

    qInfo().noquote() << QStringLiteral("database discovery finished: root=%1 accounts=%2 databases=%3 error=%4")
                             .arg(result.rootPath)
                             .arg(result.accountCount)
                             .arg(entryCount)
                             .arg(result.error);

    emit rootPathChanged();
    emit databasesChanged();
}

const DatabaseListEntry* DatabaseController::entryForRole(const QString& role) const
{
    for (const auto& entry : databaseModel_.entries()) {
        if (ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, role)) {
            return &entry;
        }
    }
    return nullptr;
}
