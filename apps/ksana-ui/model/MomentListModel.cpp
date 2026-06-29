#include "model/MomentListModel.h"

#include <utility>

MomentListModel::MomentListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int MomentListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries_.size();
}

QVariant MomentListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case ContentRole:
        return entry.content;
    case IdRole:
        return entry.id;
    case UsernameRole:
        return entry.username;
    case NicknameRole:
        return entry.nickname;
    case CreateTimeRole:
        return entry.createTime;
    case LocationRole:
        return entry.location;
    case TypeRole:
        return entry.type;
    case MediaCountRole:
        return entry.mediaCount;
    case LikeCountRole:
        return entry.likeCount;
    case CommentCountRole:
        return entry.commentCount;
    default:
        return {};
    }
}

QHash<int, QByteArray> MomentListModel::roleNames() const
{
    return {
        {IdRole, "momentId"},
        {UsernameRole, "username"},
        {NicknameRole, "nickname"},
        {ContentRole, "content"},
        {CreateTimeRole, "createTime"},
        {LocationRole, "location"},
        {TypeRole, "momentType"},
        {MediaCountRole, "mediaCount"},
        {LikeCountRole, "likeCount"},
        {CommentCountRole, "commentCount"},
    };
}

void MomentListModel::setEntries(QVector<MomentListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void MomentListModel::clear()
{
    setEntries({});
}
