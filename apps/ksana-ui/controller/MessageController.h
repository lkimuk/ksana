#ifndef KSANA_UI_MESSAGE_CONTROLLER_H
#define KSANA_UI_MESSAGE_CONTROLLER_H

#include "controller/ChatAnalysis.h"
#include "model/ChatConversationListModel.h"
#include "model/ChatMessageListModel.h"

#include <QFutureWatcher>
#include <QObject>
#include <QSortFilterProxyModel>
#include <QVariantList>

#include <memory>

struct MessageHistory;

class MessageController : public QObject {
    Q_OBJECT
    Q_PROPERTY(ChatMessageListModel* messageModel READ messageModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* filteredConversations READ filteredConversations CONSTANT)
    Q_PROPERTY(ChatConversationListModel* conversationModel READ conversationModel CONSTANT)
    Q_PROPERTY(ChatMessageListModel* threadMessageModel READ threadMessageModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool hasOlderMessages READ hasOlderMessages NOTIFY pagingChanged)
    Q_PROPERTY(bool pageLoading READ pageLoading NOTIFY pagingChanged)
    Q_PROPERTY(QString pageError READ pageError NOTIFY pagingChanged)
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
    Q_PROPERTY(QUrl selectedConversationAvatarUrl READ selectedConversationAvatarUrl NOTIFY conversationChanged)
    Q_PROPERTY(bool selectedConversationGroup READ selectedConversationGroup NOTIFY conversationChanged)
    Q_PROPERTY(int selectedConversationMessageCount READ selectedConversationMessageCount NOTIFY conversationChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(ChatAnalysis* analysis READ analysis CONSTANT)
    Q_PROPERTY(ChatAnalysis* globalAnalysis READ globalAnalysis CONSTANT)
    Q_PROPERTY(bool heatmapBusy READ heatmapBusy NOTIFY heatmapChanged)
    Q_PROPERTY(QString heatmapConversationId READ heatmapConversationId NOTIFY heatmapChanged)
    Q_PROPERTY(QString heatmapTitle READ heatmapTitle NOTIFY heatmapChanged)
    Q_PROPERTY(QString heatmapRangeText READ heatmapRangeText NOTIFY heatmapChanged)
    Q_PROPERTY(QString heatmapError READ heatmapError NOTIFY heatmapChanged)
    Q_PROPERTY(QVariantList heatmapCells READ heatmapCells NOTIFY heatmapChanged)
    Q_PROPERTY(QVariantList heatmapMonthLabels READ heatmapMonthLabels NOTIFY heatmapChanged)
    Q_PROPERTY(int heatmapTotalCount READ heatmapTotalCount NOTIFY heatmapChanged)
    Q_PROPERTY(int heatmapActiveDays READ heatmapActiveDays NOTIFY heatmapChanged)
    Q_PROPERTY(int heatmapMaxCount READ heatmapMaxCount NOTIFY heatmapChanged)
    Q_PROPERTY(int heatmapLongestStreak READ heatmapLongestStreak NOTIFY heatmapChanged)

public:
    explicit MessageController(QObject* parent = nullptr);
    ~MessageController() override;

    [[nodiscard]] ChatMessageListModel* messageModel();
    [[nodiscard]] ChatConversationListModel* conversationModel();
    [[nodiscard]] ChatMessageListModel* threadMessageModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] QString messageDbPath() const;
    [[nodiscard]] bool hasOlderMessages() const;
    [[nodiscard]] bool pageLoading() const { return pageWatcher_ != nullptr; }
    [[nodiscard]] QString pageError() const { return pageError_; }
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
    [[nodiscard]] QUrl selectedConversationAvatarUrl() const;
    [[nodiscard]] bool selectedConversationGroup() const noexcept;
    [[nodiscard]] int selectedConversationMessageCount() const noexcept;
    [[nodiscard]] QString status() const;
    [[nodiscard]] bool heatmapBusy() const noexcept;
    [[nodiscard]] QString heatmapConversationId() const;
    [[nodiscard]] QString heatmapTitle() const;
    [[nodiscard]] QString heatmapRangeText() const;
    [[nodiscard]] QString heatmapError() const;
    [[nodiscard]] QVariantList heatmapCells() const;
    [[nodiscard]] QVariantList heatmapMonthLabels() const;
    [[nodiscard]] int heatmapTotalCount() const noexcept;
    [[nodiscard]] int heatmapActiveDays() const noexcept;
    [[nodiscard]] int heatmapMaxCount() const noexcept;
    [[nodiscard]] int heatmapLongestStreak() const noexcept;

    void setMessageDbPath(const QString& value);
    void setContactsDbPath(const QString& value);
    void setHeadImagesDbPath(const QString& value);
    void setAvatarOutputDir(const QString& value);
    void setSelfUsername(const QString& value);
    void setGroupOnly(bool value);
    void setLimitPerTable(int value);

    [[nodiscard]] QAbstractItemModel* filteredConversations() { return &filteredConversations_; }
    Q_INVOKABLE void useMessageArtifacts(const QStringList& paths);
    Q_INVOKABLE void loadOlderMessages();
    Q_INVOKABLE void filterConversations(const QString& query);
    Q_INVOKABLE void loadMessages(const QString& emoticonDbPath = {});
    Q_INVOKABLE void selectConversation(const QString& conversationId);
    [[nodiscard]] ChatAnalysis* analysis() { return &analysis_; }
    [[nodiscard]] ChatAnalysis* globalAnalysis() { return &globalAnalysis_; }
    Q_INVOKABLE bool openGlobalAnalysis();
    Q_INVOKABLE bool openAnalysis(const QString& conversationId, int range = 0);
    Q_INVOKABLE void openHeatmap(const QString& conversationId, const QString& title);
    Q_INVOKABLE void clearHeatmap();
    Q_INVOKABLE void clear();
    void resetAccount(const QString& subdirectory, const QString& accountRoot = {});

    struct Request {
        QStringList paths;
        QString contactsDbPath;
        QString headImagesDbPath;
        QString emoticonDbPath;
        QString accountRoot;
        QString avatarOutputDir;
        QString selfUsername;
        bool groupOnly = false;
        int limitPerTable = 100;
    };

    struct Result {
        std::shared_ptr<MessageHistory> history;
        QVector<ChatMessageListEntry> previews;
        QVector<ChatConversationListEntry> conversations;
        QVector<ChatMessageListEntry> thread;
        QString status;
        int total = 0;
    };

    struct Page {
        QVector<ChatMessageListEntry> entries;
        QString error;
    };

    struct HeatmapRequest {
        std::shared_ptr<MessageHistory> history;
        QString conversationId;
    };

    struct HeatmapResult {
        QString conversationId;
        QVariantList cells;
        QVariantList monthLabels;
        QString rangeText;
        QString error;
        int totalCount = 0;
        int activeDays = 0;
        int maxCount = 0;
        int longestStreak = 0;
    };

signals:
    void busyChanged();
    void optionsChanged();
    void summaryChanged();
    void conversationChanged();
    void pagingChanged();
    void threadReady();
    void prependingHistory(int count);
    void historyPrepended();
    void statusChanged();
    void heatmapChanged();

private:
    void setBusy(bool value);
    void setStatus(QString status);
    void cancelPage();
    void startPage(int offset);
    void setSelection(const ChatConversationListEntry& conversation);
    void finish(Result result);
    void cancelHeatmap();
    void resetHeatmap();

    ChatAnalysis analysis_, globalAnalysis_;
    ChatMessageListModel messageModel_;
    ChatConversationListModel conversationModel_;
    QSortFilterProxyModel filteredConversations_;
    ChatMessageListModel threadMessageModel_;
    QFutureWatcher<Result>* watcher_ = nullptr;
    QFutureWatcher<HeatmapResult>* heatmapWatcher_ = nullptr;
    bool busy_ = false;
    QStringList paths_;
    std::shared_ptr<MessageHistory> history_;
    QFutureWatcher<Page>* pageWatcher_ = nullptr;
    QString pageError_;
    QUrl selectedAvatar_;
    QString contactsDbPath_;
    QString headImagesDbPath_;
    QString accountSubdirectory_;
    QString accountRoot_;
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
    bool heatmapBusy_ = false;
    QString heatmapConversationId_;
    QString heatmapTitle_;
    QString heatmapRangeText_;
    QString heatmapError_;
    QVariantList heatmapCells_;
    QVariantList heatmapMonthLabels_;
    int heatmapTotalCount_ = 0;
    int heatmapActiveDays_ = 0;
    int heatmapMaxCount_ = 0;
    int heatmapLongestStreak_ = 0;
};

#endif // KSANA_UI_MESSAGE_CONTROLLER_H
