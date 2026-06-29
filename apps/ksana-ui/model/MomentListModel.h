#ifndef KSANA_UI_MOMENT_LIST_MODEL_H
#define KSANA_UI_MOMENT_LIST_MODEL_H

#include <QAbstractListModel>
#include <QVector>

struct MomentListEntry {
    QString id;
    QString username;
    QString nickname;
    QString content;
    QString createTime;
    QString location;
    int type = 0;
    int mediaCount = 0;
    int likeCount = 0;
    int commentCount = 0;
};

class MomentListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        UsernameRole,
        NicknameRole,
        ContentRole,
        CreateTimeRole,
        LocationRole,
        TypeRole,
        MediaCountRole,
        LikeCountRole,
        CommentCountRole,
    };

    explicit MomentListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<MomentListEntry> entries);
    void clear();

private:
    QVector<MomentListEntry> entries_;
};

#endif // KSANA_UI_MOMENT_LIST_MODEL_H
