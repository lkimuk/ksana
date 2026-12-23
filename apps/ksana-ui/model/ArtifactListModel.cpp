#include "model/ArtifactListModel.h"

#include <utility>

ArtifactListModel::ArtifactListModel(QObject* parent)
    : QAbstractListModel(parent)
{
    failures_.setFilterRole(KindRole);
    failures_.setFilterRegularExpression(QStringLiteral("^failed$"));
    failures_.setSourceModel(this);
    connect(&failures_, &QAbstractItemModel::modelReset, this, &ArtifactListModel::failureCountChanged);
    connect(&failures_, &QAbstractItemModel::rowsInserted, this, &ArtifactListModel::failureCountChanged);
    connect(&failures_, &QAbstractItemModel::rowsRemoved, this, &ArtifactListModel::failureCountChanged);
}

int ArtifactListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries_.size();
}

QVariant ArtifactListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case KindRole:
        return entry.kind;
    case PathRole:
        return entry.path;
    case DetailRole:
        return entry.detail;
    case LevelRole:
        return entry.level;
    default:
        return {};
    }
}

QHash<int, QByteArray> ArtifactListModel::roleNames() const
{
    return {
        {KindRole, "kind"},
        {PathRole, "path"},
        {DetailRole, "detail"},
        {LevelRole, "level"},
    };
}

void ArtifactListModel::setEntries(QVector<ArtifactListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void ArtifactListModel::addEntry(ArtifactListEntry entry)
{
    const auto row = entries_.size();
    beginInsertRows({}, row, row);
    entries_.push_back(std::move(entry));
    endInsertRows();
}

void ArtifactListModel::clear()
{
    setEntries({});
}
