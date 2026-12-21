#ifndef KSANA_UI_MESSAGE_CONTROLLER_H
#define KSANA_UI_MESSAGE_CONTROLLER_H

#include "model/ChatConversationListModel.h"
#include "model/ChatMessageListModel.h"

#include <QFutureWatcher>
#include <QObject>
#include <QSortFilterProxyModel>

class MessageController : public QObject {
    Q_OBJECT
    Q_PROPERTY(ChatMessageListModel* messageModel READ messageModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* filteredConversations READ filteredConversations CONSTANT)
    Q_PROPERTY(ChatConversationListModel* conversationModel READ conversationModel CONSTANT)
    Q_PROPERTY(ChatMessageListModel* threadMessageModel READ threadMessageModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString messageDbPath READ messageDbPath WRITE setMessageDbPath NOTIFY optionsChanged)
    Q_PROPERTY(QString contactsDbPath READ contactsDbPath WRITE setContactsDbPath NOTIFY optionsChanged)
    Q_PROPERTY(QString headImagesDbPath READ headImagesDbPath WRITE setHeadImagesDbPath NOTIFY optionsChanged)
    Q_PROPERTY(QString avatarOutputDir READ avatarOutputDir WRITE setAvatarOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(QString selfUsername READ selfUsername WRITE setSelfUsername NOTIFY optionsChanged)
    Q_PROPERTY(bool groupOnly READ groupOnly WRITE setGroupOnly NOTIFY optionsChanged)
    Q_PROPERTY(int limitPerTable READ limitPerTable WRITE setLimitPerTable NOTIFY optionsChanged)
    Q_PROPERTY(int exportedCount READ exportedCount NOTIFY summaryChanged)
    Q_PROPERTY(int conversationCount READ conversationCount NOTIFY summaryChanged)
    Q_PROPERTY(QString selectedConversationId READ selectedConversationId NOTIFY conversationChanged)
    Q_PROPERTY(QString selectedConversationTitle READ selectedConversationTitle NOTIFY conversationChanged)
    Q_PROPERTY(bool selectedConversationGroup READ selectedConversationGroup NOTIFY conversationChanged)
    Q_PROPERTY(int selectedConversationMessageCount READ selectedConversationMessageCount NOTIFY conversationChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    explicit MessageController(QObject* parent = nullptr);
    ~MessageController() override;

    [[nodiscard]] ChatMessageListModel* messageModel();
    [[nodiscard]] ChatConversationListModel* conversationModel();
    [[nodiscard]] ChatMessageListModel* threadMessageModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] QString messageDbPath() const;
    [[nodiscard]] QString contactsDbPath() const;
    [[nodiscard]] QString headImagesDbPath() const;
    [[nodiscard]] QString avatarOutputDir() const;
    [[nodiscard]] QString selfUsername() const;
    [[nodiscard]] bool groupOnly() const noexcept;
    [[nodiscard]] int limitPerTable() const noexcept;
    [[nodiscard]] int exportedCount() const noexcept;
    [[nodiscard]] int conversationCount() const noexcept;
    [[nodiscard]] QString selectedConversationId() const;
    [[nodiscard]] QString selectedConversationTitle() const;
    [[nodiscard]] bool selectedConversationGroup() const noexcept;
    [[nodiscard]] int selectedConversationMessageCount() const noexcept;
    [[nodiscard]] QString status() const;

    void setMessageDbPath(const QString& value);
    void setContactsDbPath(const QString& value);
    void setHeadImagesDbPath(const QString& value);
    void setAvatarOutputDir(const QString& value);
    void setSelfUsername(const QString& value);
    void setGroupOnly(bool value);
    void setLimitPerTable(int value);

    [[nodiscard]] QAbstractItemModel* filteredConversations() { return &filteredConversations_; }
    Q_INVOKABLE void filterConversations(const QString& query) { filteredConversations_.setFilterFixedString(query.trimmed()); }
    Q_INVOKABLE void loadMessages();
    Q_INVOKABLE void selectConversation(const QString& conversationId);
    Q_INVOKABLE void clear();
    void resetAccount(const QString& subdirectory);

    struct Request {
        QString messageDbPath;
        QString contactsDbPath;
        QString headImagesDbPath;
        QString avatarOutputDir;
        QString selfUsername;
        bool groupOnly = false;
        int limitPerTable = 100;
    };

    struct Result {
        QVector<ChatMessageListEntry> entries;
        QString status;
        int outgoingCount = 0;
    };

signals:
    void busyChanged();
    void optionsChanged();
    void summaryChanged();
    void conversationChanged();
    void statusChanged();

private:
    void setBusy(bool value);
    void setStatus(QString status);
    void rebuildConversations();
    void updateThreadMessages();
    void finish(Result result);

    ChatMessageListModel messageModel_;
    ChatConversationListModel conversationModel_;
    QSortFilterProxyModel filteredConversations_;
    ChatMessageListModel threadMessageModel_;
    QFutureWatcher<Result>* watcher_ = nullptr;
    bool busy_ = false;
    QString messageDbPath_;
    QString contactsDbPath_;
    QString headImagesDbPath_;
    QString accountSubdirectory_;
    QString avatarOutputDir_;
    QString selfUsername_;
    bool groupOnly_ = false;
    int limitPerTable_ = 100;
    int exportedCount_ = 0;
    QString selectedConversationId_;
    QString selectedConversationTitle_;
    bool selectedConversationGroup_ = false;
    int selectedConversationMessageCount_ = 0;
    QString status_ = QStringLiteral("Ready");
};

#endif // KSANA_UI_MESSAGE_CONTROLLER_H
