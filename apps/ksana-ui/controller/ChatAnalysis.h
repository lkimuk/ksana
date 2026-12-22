#pragma once

#include "service/ChatKeywords.h"
#include <QAbstractListModel>
#include <QUrl>
#include <memory>
#include <optional>

class AnalysisDetails final : public QAbstractListModel {
public:
    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : int(rows_.size()); }
    QHash<int, QByteArray> roleNames() const override { return {{Qt::UserRole, "detail"}}; }
    QVariant data(const QModelIndex& index, int role) const override;
    void append(const QVariantList& items);
    void clear();
    const QVariantList& rows() const { return rows_; }
private:
    QVariantList rows_;
};

class ChatAnalysis : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QUrl avatar READ avatar NOTIFY changed)
    Q_PROPERTY(int range READ range NOTIFY changed)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool statsBusy READ statsBusy NOTIFY changed)
    Q_PROPERTY(bool keywordsBusy READ keywordsBusy NOTIFY changed)
    Q_PROPERTY(bool detailsBusy READ detailsBusy NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString keywordError READ keywordError NOTIFY changed)
    Q_PROPERTY(QString detailError READ detailError NOTIFY changed)
    Q_PROPERTY(QVariantList words READ words NOTIFY keywordsChanged)
    Q_PROPERTY(QVariantList emoji READ emoji NOTIFY keywordsChanged)
    Q_PROPERTY(QVariantList phrases READ phrases NOTIFY keywordsChanged)
    Q_PROPERTY(QVariantList people READ people NOTIFY keywordsChanged)
    Q_PROPERTY(QVariantList places READ places NOTIFY keywordsChanged)
    Q_PROPERTY(bool indexed READ indexed NOTIFY keywordsChanged)
    Q_PROPERTY(QAbstractItemModel* detailModel READ detailModel CONSTANT)
    Q_PROPERTY(int matches READ matches NOTIFY detailsChanged)
public:
    using QObject::QObject;
    ~ChatAnalysis() override;
    QString title() const { return title_; }
    QUrl avatar() const { return avatar_; }
    int range() const { return range_; }
    QVariantMap stats() const { return stats_; }
    bool busy() const { return statsBusy() || keywordsBusy() || detailsBusy(); }
    bool statsBusy() const { return bool(statsTask_.token); }
    bool keywordsBusy() const { return bool(keywordTask_.token); }
    bool detailsBusy() const { return bool(detailTask_.token); }
    QString error() const { return statsTask_.error; }
    QString keywordError() const { return keywordTask_.error; }
    QString detailError() const { return detailTask_.error; }
    QVariantList words() const { return keywords_.words; }
    QVariantList emoji() const { return keywords_.emoji; }
    QVariantList phrases() const { return keywords_.phrases; }
    QVariantList people() const { return keywords_.people; }
    QVariantList places() const { return keywords_.places; }
    bool indexed() const { return indexed_; }
    QAbstractItemModel* detailModel() { return &details_; }
    const QVariantList& details() const { return details_.rows(); }
    int matches() const { return positions_.size(); }

    void open(const ksana::core::chat_history& archive, QString id, QString title, QUrl avatar, int count);
    Q_INVOKABLE void setRange(int range);
    Q_INVOKABLE void loadKeywords();
    Q_INVOKABLE void showKeyword(const QString& key);
    Q_INVOKABLE void showMoment(int position);
    Q_INVOKABLE void moreDetails();
    Q_INVOKABLE void clearDetails();
    Q_INVOKABLE void clear();

signals:
    void changed();
    void statsChanged();
    void keywordsChanged();
    void detailsChanged();
    void dismissed();

private:
    struct Task {
        std::shared_ptr<std::atomic_bool> token;
        QString error;
        void reset();
    };
    Task statsTask_, keywordTask_, detailTask_;
    template<typename Work, typename Apply> void run(Task& task, Work work, Apply apply);
    std::optional<ksana::core::chat_history> archive_;
    std::optional<ksana::ui::ActivityLog> log_;
    QString id_, title_;
    QDate today_;
    QUrl avatar_;
    int range_ = 0, count_ = 0;
    QVariantMap stats_;
    ksana::ui::KeywordIndex keywords_;
    bool indexed_ = false;
    QVector<int> positions_;
    int focus_ = -1;
    AnalysisDetails details_;
};
