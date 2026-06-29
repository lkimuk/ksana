#ifndef KSANA_UI_IMAGE_RECOVERY_LIST_MODEL_H
#define KSANA_UI_IMAGE_RECOVERY_LIST_MODEL_H

#include <QAbstractListModel>
#include <QVector>

struct ImageRecoveryListEntry {
    QString localId;
    QString username;
    QString md5;
    QString resourcePath;
    QString outputPath;
    QString status;
    QString error;
};

class ImageRecoveryListModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        LocalIdRole = Qt::UserRole + 1,
        UsernameRole,
        Md5Role,
        ResourcePathRole,
        OutputPathRole,
        StatusRole,
        ErrorRole,
    };

    explicit ImageRecoveryListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setEntries(QVector<ImageRecoveryListEntry> entries);
    void clear();

private:
    QVector<ImageRecoveryListEntry> entries_;
};

#endif // KSANA_UI_IMAGE_RECOVERY_LIST_MODEL_H
