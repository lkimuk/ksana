#include "model/ChatMessageListModel.h"

#include <utility>

ChatMessageListModel::ChatMessageListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int ChatMessageListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries_.size();
}

QVariant ChatMessageListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case ContentRole:
        return entry.content;
    case KindRole:
        return entry.kind;
    case ConversationRole:
        return entry.conversation;
    case SenderRole:
        return entry.sender;
    case DisplayNameRole:
        return entry.displayName;
    case SourceTableRole:
        return entry.sourceTable;
    case CreateTimeRole:
        return entry.createTime;
    case OutgoingRole:
        return entry.outgoing;
    case GroupRole:
        return entry.group;
    default:
        return {};
    }
}

QHash<int, QByteArray> ChatMessageListModel::roleNames() const
{
    return {
        {KindRole, "kind"},
        {ConversationRole, "conversation"},
        {SenderRole, "sender"},
        {DisplayNameRole, "displayName"},
        {ContentRole, "content"},
        {SourceTableRole, "sourceTable"},
        {CreateTimeRole, "createTime"},
        {OutgoingRole, "outgoing"},
        {GroupRole, "group"},
    };
}

void ChatMessageListModel::setEntries(QVector<ChatMessageListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void ChatMessageListModel::clear()
{
    setEntries({});
}
