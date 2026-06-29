#include "model/ImageRecoveryListModel.h"

#include <utility>

ImageRecoveryListModel::ImageRecoveryListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int ImageRecoveryListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries_.size();
}

QVariant ImageRecoveryListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case StatusRole:
        return entry.status;
    case LocalIdRole:
        return entry.localId;
    case UsernameRole:
        return entry.username;
    case Md5Role:
        return entry.md5;
    case ResourcePathRole:
        return entry.resourcePath;
    case OutputPathRole:
        return entry.outputPath;
    case ErrorRole:
        return entry.error;
    default:
        return {};
    }
}

QHash<int, QByteArray> ImageRecoveryListModel::roleNames() const
{
    return {
        {LocalIdRole, "localId"},
        {UsernameRole, "username"},
        {Md5Role, "md5"},
        {ResourcePathRole, "resourcePath"},
        {OutputPathRole, "outputPath"},
        {StatusRole, "status"},
        {ErrorRole, "error"},
    };
}

void ImageRecoveryListModel::setEntries(QVector<ImageRecoveryListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void ImageRecoveryListModel::clear()
{
    setEntries({});
}
