#include "controller/DatabaseController.h"

#include "service/UiPaths.h"
#include "service/WorkflowRoles.h"

#include <ksana/ksana.h>

#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QMap>
#include <QSet>
#include <QSettings>
#include <QVariantMap>
#include <QtConcurrent>

#include <algorithm>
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

QString clean_account_id(QString accountId)
{
    accountId = accountId.trimmed();
    if (!accountId.startsWith(QStringLiteral("wxid_"))) {
        return accountId;
    }

    const auto lastUnderscore = accountId.lastIndexOf(QLatin1Char('_'));
    if (lastUnderscore > QStringLiteral("wxid_").size()) {
        return accountId.left(lastUnderscore);
    }
    return accountId;
}

QString storage_display_name(const QString& storageName)
{
    const auto normalized = storageName.trimmed().toLower();
    if (normalized == QStringLiteral("message")) {
        return QStringLiteral("Messages");
    }
    if (normalized == QStringLiteral("contact")) {
        return QStringLiteral("Contacts");
    }
    if (normalized == QStringLiteral("sns")) {
        return QStringLiteral("Moments");
    }
    if (normalized == QStringLiteral("head_image")) {
        return QStringLiteral("Avatars");
    }
    if (normalized == QStringLiteral("emoticon")) {
        return QStringLiteral("Stickers");
    }
    if (normalized == QStringLiteral("favorite")) {
        return QStringLiteral("Favorites");
    }
    if (normalized == QStringLiteral("bizchat")) {
        return QStringLiteral("Biz chats");
    }
    if (normalized == QStringLiteral("hardlink")) {
        return QStringLiteral("Files");
    }
    if (normalized == QStringLiteral("general")) {
        return QStringLiteral("General");
    }
    return storageName.isEmpty() ? QStringLiteral("Other") : storageName;
}

QString storage_description(const QString& storageName)
{
    const auto normalized = storageName.trimmed().toLower();
    if (normalized == QStringLiteral("message")) {
        return QStringLiteral("Conversation records and message resources");
    }
    if (normalized == QStringLiteral("contact")) {
        return QStringLiteral("Contacts, groups, aliases, and profile metadata");
    }
    if (normalized == QStringLiteral("sns")) {
        return QStringLiteral("Moments timeline data");
    }
    if (normalized == QStringLiteral("head_image")) {
        return QStringLiteral("Avatar and profile image indexes");
    }
    if (normalized == QStringLiteral("emoticon")) {
        return QStringLiteral("Sticker and emoji metadata");
    }
    if (normalized == QStringLiteral("favorite")) {
        return QStringLiteral("Favorite items and saved content");
    }
    if (normalized == QStringLiteral("bizchat")) {
        return QStringLiteral("Enterprise chat metadata");
    }
    if (normalized == QStringLiteral("hardlink")) {
        return QStringLiteral("File attachment index");
    }
    return QStringLiteral("Auxiliary WeChat storage");
}

int storage_priority(const QString& storageName)
{
    const auto normalized = storageName.trimmed().toLower();
    if (normalized == QStringLiteral("message")) {
        return 0;
    }
    if (normalized == QStringLiteral("contact")) {
        return 1;
    }
    if (normalized == QStringLiteral("sns")) {
        return 2;
    }
    if (normalized == QStringLiteral("head_image")) {
        return 3;
    }
    if (normalized == QStringLiteral("emoticon")) {
        return 4;
    }
    if (normalized == QStringLiteral("favorite")) {
        return 5;
    }
    return 20;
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
    return static_cast<int>(accountIds().size());
}

QStringList DatabaseController::accountIds() const
{
    QStringList ids;
    for (const auto& entry : allEntries_) {
        if (!entry.accountId.isEmpty() && !ids.contains(entry.accountId)) {
            ids.push_back(entry.accountId);
        }
    }
    return ids;
}

QString DatabaseController::rootKey() const
{
    auto path = QDir(QDir::fromNativeSeparators(rootPath_)).absolutePath();
#ifdef Q_OS_WIN
    path = path.toCaseFolded();
#endif
    return QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex().left(16));
}

QString DatabaseController::selectedAccountRoot() const
{
    const auto& entries = databaseModel_.entries();
    return entries.isEmpty() ? QString{} : entries.first().accountRoot;
}

QString DatabaseController::accountSubdirectory() const
{
    if (selectedAccount_.isEmpty()) {
        return {};
    }
    return QStringLiteral("accounts/") + rootKey() + QLatin1Char('/') + selectedAccount_;
}

void DatabaseController::selectAccount(const QString& accountId)
{
    if (busy_ || accountId == selectedAccount_ || !accountIds().contains(accountId)) {
        return;
    }
    QSettings().setValue(QStringLiteral("accounts/") + rootKey(), accountId);
    applyAccount(accountId);
    emit databasesChanged();
    emit accountReady();
}

void DatabaseController::applyAccount(const QString& accountId)
{
    selectedAccount_ = accountId;
    QVector<DatabaseListEntry> entries;
    for (const auto& entry : allEntries_) {
        if (entry.accountId == selectedAccount_) {
            entries.push_back(entry);
        }
    }
    databaseModel_.setEntries(std::move(entries));
    if (!selectedAccount_.isEmpty()) {
        setStatus(QStringLiteral("%1 · %2 databases").arg(selectedAccount_).arg(databaseCount()));
    }
}

QVariantList DatabaseController::accountSummaries() const
{
    struct AccountSummary {
        QString accountId;
        QString accountRoot;
        int databaseCount = 0;
        QSet<QString> storages;
        bool hasMessages = false;
        bool hasContacts = false;
        bool hasMoments = false;
        bool hasMedia = false;
    };

    QMap<QString, AccountSummary> summaries;
    for (const auto& entry : allEntries_) {
        const auto key = entry.accountId.isEmpty() ? QStringLiteral("Unknown account") : entry.accountId;
        auto& summary = summaries[key];
        summary.accountId = key;
        if (summary.accountRoot.isEmpty()) {
            summary.accountRoot = entry.accountRoot;
        }
        ++summary.databaseCount;
        if (!entry.storageName.isEmpty()) {
            summary.storages.insert(entry.storageName);
        }
        summary.hasMessages = summary.hasMessages
            || ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, QStringLiteral("message"));
        summary.hasContacts = summary.hasContacts
            || ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, QStringLiteral("contacts"));
        summary.hasMoments = summary.hasMoments
            || ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, QStringLiteral("moments"));
        summary.hasMedia = summary.hasMedia
            || ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, QStringLiteral("message-resource"))
            || ksana::ui::databaseMatchesWorkflowRole(entry.storageName, entry.fileName, QStringLiteral("head-images"));
    }

    QVariantList result;
    for (const auto& summary : summaries) {
        QStringList storageNames;
        for (const auto& storageName : summary.storages) {
            storageNames.push_back(storageName);
        }
        storageNames.sort(Qt::CaseInsensitive);

        QStringList capabilities;
        if (summary.hasMessages) {
            capabilities.push_back(QStringLiteral("Messages"));
        }
        if (summary.hasContacts) {
            capabilities.push_back(QStringLiteral("Contacts"));
        }
        if (summary.hasMoments) {
            capabilities.push_back(QStringLiteral("Moments"));
        }
        if (summary.hasMedia) {
            capabilities.push_back(QStringLiteral("Media"));
        }
        if (capabilities.isEmpty()) {
            capabilities.push_back(QStringLiteral("Metadata"));
        }

        QVariantMap item;
        item.insert(QStringLiteral("accountId"), summary.accountId);
        item.insert(QStringLiteral("displayId"), clean_account_id(summary.accountId));
        item.insert(QStringLiteral("accountRoot"), summary.accountRoot);
        item.insert(QStringLiteral("databaseCount"), summary.databaseCount);
        item.insert(QStringLiteral("storageCount"), storageNames.size());
        item.insert(QStringLiteral("storages"), storageNames);
        item.insert(QStringLiteral("capabilities"), capabilities);
        item.insert(QStringLiteral("hasMessages"), summary.hasMessages);
        item.insert(QStringLiteral("hasContacts"), summary.hasContacts);
        item.insert(QStringLiteral("hasMoments"), summary.hasMoments);
        item.insert(QStringLiteral("hasMedia"), summary.hasMedia);
        result.push_back(item);
    }
    return result;
}

QVariantList DatabaseController::storageSummaries() const
{
    struct StorageSummary {
        QString storageName;
        int databaseCount = 0;
        QSet<QString> accounts;
    };

    QMap<QString, StorageSummary> summaries;
    for (const auto& entry : databaseModel_.entries()) {
        const auto key = entry.storageName.isEmpty() ? QStringLiteral("other") : entry.storageName;
        auto& summary = summaries[key];
        summary.storageName = key;
        ++summary.databaseCount;
        if (!entry.accountId.isEmpty()) {
            summary.accounts.insert(entry.accountId);
        }
    }

    QList<StorageSummary> ordered = summaries.values();
    std::sort(ordered.begin(), ordered.end(), [](const StorageSummary& left, const StorageSummary& right) {
        const auto leftPriority = storage_priority(left.storageName);
        const auto rightPriority = storage_priority(right.storageName);
        if (leftPriority != rightPriority) {
            return leftPriority < rightPriority;
        }
        return left.storageName.compare(right.storageName, Qt::CaseInsensitive) < 0;
    });

    QVariantList result;
    for (const auto& summary : ordered) {
        QVariantMap item;
        item.insert(QStringLiteral("storageName"), summary.storageName);
        item.insert(QStringLiteral("displayName"), storage_display_name(summary.storageName));
        item.insert(QStringLiteral("description"), storage_description(summary.storageName));
        item.insert(QStringLiteral("databaseCount"), summary.databaseCount);
        item.insert(QStringLiteral("accountCount"), summary.accounts.size());
        item.insert(QStringLiteral("priority"), storage_priority(summary.storageName));
        result.push_back(item);
    }
    return result;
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

QString DatabaseController::selfUsernameForRole(const QString& role) const
{
    const auto* entry = entryForRole(role);
    return entry ? clean_account_id(entry->accountId) : QString();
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
    allEntries_.clear();
    rootPath_.clear();
    applyAccount({});
    setStatus(QStringLiteral("Ready"));
    emit rootPathChanged();
    emit databasesChanged();
    emit accountReady();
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
    rootPath_ = result.rootPath;
    if (!result.error.isEmpty()) {
        result.entries.clear();
    }
    allEntries_ = std::move(result.entries);
    const auto entryCount = allEntries_.size();
    const auto ids = accountIds();
    const auto saved = QSettings().value(QStringLiteral("accounts/") + rootKey()).toString();
    applyAccount(ids.contains(saved) ? saved : ids.value(0));

    if (!result.error.isEmpty()) {
        setStatus(QStringLiteral("Discovery failed: ") + result.error);
    }
    else if (entryCount == 0) {
        setStatus(QStringLiteral("No databases found under %1").arg(result.rootPath));
    }
    setBusy(false);

    qInfo().noquote() << QStringLiteral("database discovery finished: root=%1 accounts=%2 databases=%3 error=%4")
                             .arg(result.rootPath)
                             .arg(result.accountCount)
                             .arg(entryCount)
                             .arg(result.error);

    emit rootPathChanged();
    emit databasesChanged();
    emit accountReady();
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
