#ifndef KSANA_UI_DECRYPTION_CONTROLLER_H
#define KSANA_UI_DECRYPTION_CONTROLLER_H

#include "model/ArtifactListModel.h"

#include <ksana/core/parallel.h>

#include <QFutureWatcher>
#include <QObject>
#include <QStringList>

#include <atomic>
#include <functional>
#include <memory>

class DecryptionController : public QObject {
    Q_OBJECT
    Q_PROPERTY(ArtifactListModel* artifactModel READ artifactModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool cancelling READ cancelling NOTIFY cancellingChanged)
    Q_PROPERTY(bool snapshotFirst READ snapshotFirst WRITE setSnapshotFirst NOTIFY optionsChanged)
    Q_PROPERTY(bool useKeyCache READ useKeyCache WRITE setUseKeyCache NOTIFY optionsChanged)
    Q_PROPERTY(bool saveKeyCache READ saveKeyCache WRITE setSaveKeyCache NOTIFY optionsChanged)
    Q_PROPERTY(bool noScan READ noScan WRITE setNoScan NOTIFY optionsChanged)
    Q_PROPERTY(QString outputDir READ outputDir WRITE setOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(QString accountOutputDir READ accountOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(QString snapshotDir READ snapshotDir WRITE setSnapshotDir NOTIFY optionsChanged)
    Q_PROPERTY(QString keyCachePath READ keyCachePath WRITE setKeyCachePath NOTIFY optionsChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString keyStatus READ keyStatus NOTIFY keyStatusChanged)
    Q_PROPERTY(QString keyDetail READ keyDetail NOTIFY keyStatusChanged)
    Q_PROPERTY(int keyCacheEntryCount READ keyCacheEntryCount NOTIFY keyStatusChanged)
    Q_PROPERTY(int cachedKeyCount READ cachedKeyCount NOTIFY keyStatusChanged)
    Q_PROPERTY(int scannedKeyCount READ scannedKeyCount NOTIFY keyStatusChanged)
    Q_PROPERTY(int cacheMissCount READ cacheMissCount NOTIFY keyStatusChanged)
    Q_PROPERTY(int targetCount READ targetCount NOTIFY summaryChanged)
    Q_PROPERTY(int decryptedCount READ decryptedCount NOTIFY summaryChanged)
    Q_PROPERTY(bool hasDecryptedSqlites READ hasDecryptedSqlites NOTIFY summaryChanged)

public:
    explicit DecryptionController(QObject* parent = nullptr);
    ~DecryptionController() override;

    [[nodiscard]] ArtifactListModel* artifactModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] bool cancelling() const noexcept;
    [[nodiscard]] bool snapshotFirst() const noexcept;
    [[nodiscard]] bool useKeyCache() const noexcept;
    [[nodiscard]] bool saveKeyCache() const noexcept;
    [[nodiscard]] bool noScan() const noexcept;
    [[nodiscard]] QString outputDir() const;
    [[nodiscard]] QString accountOutputDir() const;
    void setAccountSubdirectory(const QString& subdirectory);
    [[nodiscard]] QString snapshotDir() const;
    [[nodiscard]] QString keyCachePath() const;
    [[nodiscard]] QString status() const;
    [[nodiscard]] QString keyStatus() const;
    [[nodiscard]] QString keyDetail() const;
    [[nodiscard]] int keyCacheEntryCount() const noexcept;
    [[nodiscard]] int cachedKeyCount() const noexcept;
    [[nodiscard]] int scannedKeyCount() const noexcept;
    [[nodiscard]] int cacheMissCount() const noexcept;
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
    Q_INVOKABLE void cancelDecryption();
    Q_INVOKABLE bool loadExistingArtifacts(const QStringList& databasePaths);
    Q_INVOKABLE QStringList decryptedSqlitePaths() const;
    Q_INVOKABLE QString artifactPathForRole(const QString& role) const;
    Q_INVOKABLE void clear();

    struct Request {
        QStringList databasePaths;
        QString outputDir;
        QString snapshotDir;
        QString keyCachePath;
        bool snapshotFirst = true;
        bool useKeyCache = true;
        bool saveKeyCache = true;
        bool noScan = false;
        std::shared_ptr<ksana::core::cancellation_token> cancel;
        std::function<void(QString, QString)> progress;
        std::function<void(quint64, quint64)> pageProgress;
    };

    struct Result {
        QVector<ArtifactListEntry> artifacts;
        QString status;
        QString keyStatus;
        QString keyDetail;
        int targetCount = 0;
        int decryptedCount = 0;
        int cachedKeyCount = 0;
        int scannedKeyCount = 0;
        int cacheMissCount = 0;
        // Stable UI category, independent of raw status text or file paths.
        QString outcome = QStringLiteral("finished");
    };

signals:
    // Only explicit runs emit these events, never discovery or loading existing files.
    void taskStarted(int targets);
    void taskFinished(int completed, const QString& outcome);
    void taskProgress(quint64 completedPages, quint64 totalPages);
    void busyChanged();
    void cancellingChanged();
    void optionsChanged();
    void statusChanged();
    void keyStatusChanged();
    void summaryChanged();

private:
    struct PageProgress {
        std::atomic<quint64> completed { 0 };
        std::atomic<quint64> total { 0 };
        std::atomic<bool> queued { false };
    };

    void setBusy(bool value);
    void setCancelling(bool value);
    void setStatus(QString status);
    void setKeyProgress(QString status, QString detail);
    void refreshKeyCacheEntryCount();
    void finish(Result result);

    ArtifactListModel artifactModel_;
    QFutureWatcher<Result>* watcher_ = nullptr;
    std::shared_ptr<ksana::core::cancellation_token> cancel_;
    std::shared_ptr<PageProgress> pageProgress_;
    bool busy_ = false;
    bool cancelling_ = false;
    bool snapshotFirst_ = true;
    bool useKeyCache_ = true;
    bool saveKeyCache_ = true;
    bool noScan_ = false;
    QString accountSubdirectory_;
    QString outputDir_;
    QString snapshotDir_;
    QString keyCachePath_;
    QString status_;
    QString keyStatus_ = QStringLiteral("Not started");
    QString keyDetail_;
    int keyCacheEntryCount_ = 0;
    int cachedKeyCount_ = 0;
    int scannedKeyCount_ = 0;
    int cacheMissCount_ = 0;
    int targetCount_ = 0;
    int decryptedCount_ = 0;
};

#endif // KSANA_UI_DECRYPTION_CONTROLLER_H
