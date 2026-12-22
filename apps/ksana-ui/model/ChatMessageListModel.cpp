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
    case QuoteAuthorRole:
        return entry.quoteAuthor;
    case QuoteTextRole:
        return entry.quoteText;
    case KindRole:
        return entry.kind;
    case ConversationRole:
        return entry.conversation;
    case ConversationTitleRole:
        return entry.conversationTitle;
    case SenderRole:
        return entry.sender;
    case SenderAvatarUrlRole:
        return entry.senderAvatarUrl;
    case StickerUrlRole:
        return entry.sticker.image.url;
    case StickerSizeRole:
        return entry.sticker.image.size;
    case StickerAnimatedRole:
        return entry.sticker.image.animated;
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
        {ConversationTitleRole, "conversationTitle"},
        {SenderRole, "sender"},
        {DisplayNameRole, "displayName"},
        {ContentRole, "content"},
        {QuoteAuthorRole, "quoteAuthor"},
        {QuoteTextRole, "quoteText"},
        {SourceTableRole, "sourceTable"},
        {CreateTimeRole, "createTime"},
        {OutgoingRole, "outgoing"},
        {GroupRole, "group"},
        {SenderAvatarUrlRole, "senderAvatarUrl"},
        {StickerUrlRole, "stickerUrl"},
        {StickerSizeRole, "stickerSize"},
        {StickerAnimatedRole, "stickerAnimated"},
    };
}

void ChatMessageListModel::setEntries(QVector<ChatMessageListEntry> entries)
{
    beginResetModel();
    entries_ = std::move(entries);
    endResetModel();
}

void ChatMessageListModel::prependEntries(QVector<ChatMessageListEntry> entries)
{
    if (entries.isEmpty()) {
        return;
    }
    beginInsertRows({}, 0, static_cast<int>(entries.size()) - 1);
    for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
        entries_.prepend(std::move(*it));
    }
    endInsertRows();
}

void ChatMessageListModel::clear()
{
    if (!entries_.isEmpty()) {
        setEntries({});
    }
}

const QVector<ChatMessageListEntry>& ChatMessageListModel::entries() const noexcept
{
    return entries_;
}
