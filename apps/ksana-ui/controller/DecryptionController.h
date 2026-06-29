#ifndef KSANA_UI_DECRYPTION_CONTROLLER_H
#define KSANA_UI_DECRYPTION_CONTROLLER_H

#include "model/ArtifactListModel.h"

#include <QFutureWatcher>
#include <QObject>
#include <QStringList>

class DecryptionController : public QObject {
    Q_OBJECT
    Q_PROPERTY(ArtifactListModel* artifactModel READ artifactModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool snapshotFirst READ snapshotFirst WRITE setSnapshotFirst NOTIFY optionsChanged)
    Q_PROPERTY(bool useKeyCache READ useKeyCache WRITE setUseKeyCache NOTIFY optionsChanged)
    Q_PROPERTY(bool saveKeyCache READ saveKeyCache WRITE setSaveKeyCache NOTIFY optionsChanged)
    Q_PROPERTY(bool noScan READ noScan WRITE setNoScan NOTIFY optionsChanged)
    Q_PROPERTY(QString outputDir READ outputDir WRITE setOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(QString snapshotDir READ snapshotDir WRITE setSnapshotDir NOTIFY optionsChanged)
    Q_PROPERTY(QString keyCachePath READ keyCachePath WRITE setKeyCachePath NOTIFY optionsChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(int targetCount READ targetCount NOTIFY summaryChanged)
    Q_PROPERTY(int decryptedCount READ decryptedCount NOTIFY summaryChanged)
    Q_PROPERTY(bool hasDecryptedSqlites READ hasDecryptedSqlites NOTIFY summaryChanged)

public:
    explicit DecryptionController(QObject* parent = nullptr);
    ~DecryptionController() override;

    [[nodiscard]] ArtifactListModel* artifactModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] bool snapshotFirst() const noexcept;
    [[nodiscard]] bool useKeyCache() const noexcept;
    [[nodiscard]] bool saveKeyCache() const noexcept;
    [[nodiscard]] bool noScan() const noexcept;
    [[nodiscard]] QString outputDir() const;
    [[nodiscard]] QString snapshotDir() const;
    [[nodiscard]] QString keyCachePath() const;
    [[nodiscard]] QString status() const;
    [[nodiscard]] int targetCount() const noexcept;
    [[nodiscard]] int decryptedCount() const noexcept;
    [[nodiscard]] bool hasDecryptedSqlites() const;

    void setSnapshotFirst(bool value);
    void setUseKeyCache(bool value);
    void setSaveKeyCache(bool value);
    void setNoScan(bool value);
    void setOutputDir(const QString& value);
    void setSnapshotDir(const QString& value);
    void setKeyCachePath(const QString& value);

    Q_INVOKABLE void decryptDatabases(const QStringList& databasePaths);
    Q_INVOKABLE QStringList decryptedSqlitePaths() const;
    Q_INVOKABLE QString artifactPathForRole(const QString& role) const;
    Q_INVOKABLE void clear();

    struct Request {
        QStringList databasePaths;
        QString outputDir;
        QString snapshotDir;
        QString keyCachePath;
        bool snapshotFirst = true;
        bool useKeyCache = false;
        bool saveKeyCache = false;
        bool noScan = false;
    };

    struct Result {
        QVector<ArtifactListEntry> artifacts;
        QString status;
        int targetCount = 0;
        int decryptedCount = 0;
    };

signals:
    void busyChanged();
    void optionsChanged();
    void statusChanged();
    void summaryChanged();

private:
    void setBusy(bool value);
    void setStatus(QString status);
    void finish(Result result);

    ArtifactListModel artifactModel_;
    QFutureWatcher<Result>* watcher_ = nullptr;
    bool busy_ = false;
    bool snapshotFirst_ = true;
    bool useKeyCache_ = false;
    bool saveKeyCache_ = false;
    bool noScan_ = false;
    QString outputDir_;
    QString snapshotDir_;
    QString keyCachePath_;
    QString status_;
    int targetCount_ = 0;
    int decryptedCount_ = 0;
};

#endif // KSANA_UI_DECRYPTION_CONTROLLER_H
