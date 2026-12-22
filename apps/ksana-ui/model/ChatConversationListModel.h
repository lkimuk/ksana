#ifndef KSANA_UI_CHAT_CONVERSATION_LIST_MODEL_H
#define KSANA_UI_CHAT_CONVERSATION_LIST_MODEL_H

#include <QAbstractListModel>
#include <QString>
#include <QUrl>
#include <QVector>

struct ChatConversationListEntry {
    QString id;
    QString title;
    QString preview;
    QString lastTime;
    QUrl avatarUrl;
    int messageCount = 0;
    bool group = false;
};

class ChatConversationListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        PreviewRole,
        LastTimeRole,
        MessageCountRole,
        GroupRole,
        SearchRole,
        AvatarUrlRole,
    };

    explicit ChatConversationListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<ChatConversationListEntry> entries);
    void clear();

    [[nodiscard]] const QVector<ChatConversationListEntry>& entries() const noexcept;

private:
    QVector<ChatConversationListEntry> entries_;
};

#endif // KSANA_UI_CHAT_CONVERSATION_LIST_MODEL_H
