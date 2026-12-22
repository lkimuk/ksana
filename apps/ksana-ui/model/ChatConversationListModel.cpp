#include "model/ChatConversationListModel.h"

#include <utility>

ChatConversationListModel::ChatConversationListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int ChatConversationListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : entries_.size();
}

QVariant ChatConversationListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const auto& entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return entry.title;
    case IdRole:
        return entry.id;
    case PreviewRole:
        return entry.preview;
    case LastTimeRole:
        return entry.lastTime;
    case MessageCountRole:
        return entry.messageCount;
    case GroupRole:
        return entry.group;
    case AvatarUrlRole:
        return entry.avatarUrl;
    case SearchRole:
        return entry.title + QLatin1Char('\n') + entry.preview;
    default:
        return {};
    }
}

QHash<int, QByteArray> ChatConversationListModel::roleNames() const
{
    return {
        {IdRole, "conversationId"},
        {TitleRole, "title"},
        {PreviewRole, "preview"},
        {LastTimeRole, "lastTime"},
        {MessageCountRole, "messageCount"},
        {GroupRole, "group"},
        {AvatarUrlRole, "avatarUrl"},
    };
}

void ChatConversationListModel::setEntries(QVector<ChatConversationListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void ChatConversationListModel::clear()
{
    setEntries({});
}

const QVector<ChatConversationListEntry>& ChatConversationListModel::entries() const noexcept
{
    return entries_;
}
