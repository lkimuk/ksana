#include "model/DatabaseListModel.h"

#include <utility>

DatabaseListModel::DatabaseListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int DatabaseListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return entries_.size();
}

QVariant DatabaseListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case FileNameRole:
        return entry.fileName;
    case AccountIdRole:
        return entry.accountId;
    case StorageNameRole:
        return entry.storageName;
    case PathRole:
        return entry.path;
    case AccountRootRole:
        return entry.accountRoot;
    default:
        return {};
    }
}

QHash<int, QByteArray> DatabaseListModel::roleNames() const
{
    return {
        {AccountIdRole, "accountId"},
        {StorageNameRole, "storageName"},
        {FileNameRole, "fileName"},
        {PathRole, "path"},
        {AccountRootRole, "accountRoot"},
    };
}

void DatabaseListModel::setEntries(QVector<DatabaseListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void DatabaseListModel::clear()
{
    setEntries({});
}

const QVector<DatabaseListEntry>& DatabaseListModel::entries() const noexcept
{
    return entries_;
}

QStringList DatabaseListModel::paths() const
{
    QStringList result;
    result.reserve(entries_.size());
    for (const auto& entry : entries_) {
        result.push_back(entry.path);
    }
    return result;
}

QStringList DatabaseListModel::pathsForStorage(const QString& storageName) const
{
    QStringList result;
    for (const auto& entry : entries_) {
        if (entry.storageName == storageName) {
            result.push_back(entry.path);
        }
    }
    return result;
}
