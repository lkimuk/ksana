#ifndef KSANA_UI_CHAT_MESSAGE_LIST_MODEL_H
#define KSANA_UI_CHAT_MESSAGE_LIST_MODEL_H

#include "service/ChatEmoticons.h"

#include <QAbstractListModel>
#include <QUrl>
#include <QVector>

struct ChatMessageListEntry {
    QString kind;
    QString conversation;
    QString conversationTitle;
    QString sender;
    QString displayName;
    QString content;
    QString quoteAuthor;
    QString quoteText;
    QString sourceTable;
    QString createTime;
    QUrl conversationAvatarUrl;
    QUrl senderAvatarUrl;
    ksana::ui::ChatSticker sticker;
    bool outgoing = false;
    bool group = false;
};

class ChatMessageListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        KindRole = Qt::UserRole + 1,
        ConversationRole,
        ConversationTitleRole,
        SenderRole,
        DisplayNameRole,
        ContentRole,
        SourceTableRole,
        CreateTimeRole,
        OutgoingRole,
        GroupRole,
        SenderAvatarUrlRole,
        StickerUrlRole,
        StickerSizeRole,
        StickerAnimatedRole,
        QuoteAuthorRole,
        QuoteTextRole,
    };

    explicit ChatMessageListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<ChatMessageListEntry> entries);
    void prependEntries(QVector<ChatMessageListEntry> entries);
    void clear();

    [[nodiscard]] const QVector<ChatMessageListEntry>& entries() const noexcept;

private:
    QVector<ChatMessageListEntry> entries_;
};

#endif // KSANA_UI_CHAT_MESSAGE_LIST_MODEL_H
