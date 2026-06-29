#ifndef KSANA_UI_DATABASE_LIST_MODEL_H
#define KSANA_UI_DATABASE_LIST_MODEL_H

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

struct DatabaseListEntry {
    QString accountId;
    QString storageName;
    QString fileName;
    QString path;
    QString accountRoot;
};

class DatabaseListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        AccountIdRole = Qt::UserRole + 1,
        StorageNameRole,
        FileNameRole,
        PathRole,
        AccountRootRole,
    };

    explicit DatabaseListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<DatabaseListEntry> entries);
    void clear();

    [[nodiscard]] const QVector<DatabaseListEntry>& entries() const noexcept;
    [[nodiscard]] QStringList paths() const;
    [[nodiscard]] QStringList pathsForStorage(const QString& storageName) const;

private:
    QVector<DatabaseListEntry> entries_;
};

#endif // KSANA_UI_DATABASE_LIST_MODEL_H
