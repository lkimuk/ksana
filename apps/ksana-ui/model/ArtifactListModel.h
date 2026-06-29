#ifndef KSANA_UI_ARTIFACT_LIST_MODEL_H
#define KSANA_UI_ARTIFACT_LIST_MODEL_H

#include <QAbstractListModel>
#include <QVector>

struct ArtifactListEntry {
    QString kind;
    QString path;
    QString detail;
    QString level;
};

class ArtifactListModel : public QAbstractListModel {
    Q_OBJECT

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

private:
    QVector<ArtifactListEntry> entries_;
};

#endif // KSANA_UI_ARTIFACT_LIST_MODEL_H
