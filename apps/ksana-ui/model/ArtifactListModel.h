#ifndef KSANA_UI_ARTIFACT_LIST_MODEL_H
#define KSANA_UI_ARTIFACT_LIST_MODEL_H

#include <QAbstractListModel>
#include <QSortFilterProxyModel>
#include <QVector>

struct ArtifactListEntry {
    QString kind;
    QString path;
    QString detail;
    QString level;
};

class ArtifactListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel* failures READ failures CONSTANT)
    Q_PROPERTY(int failureCount READ failureCount NOTIFY failureCountChanged)

public:
    enum Role {
        KindRole = Qt::UserRole + 1,
        PathRole,
        DetailRole,
        LevelRole,
    };

    explicit ArtifactListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<ArtifactListEntry> entries);
    void addEntry(ArtifactListEntry entry);
    void clear();

    // Filtering the view must never change which entries are available to other consumers.
    QAbstractItemModel* failures() { return &failures_; }
    [[nodiscard]] int failureCount() const { return failures_.rowCount(); }

signals:
    void failureCountChanged();

private:
    QVector<ArtifactListEntry> entries_;
    QSortFilterProxyModel failures_;
};

#endif // KSANA_UI_ARTIFACT_LIST_MODEL_H
