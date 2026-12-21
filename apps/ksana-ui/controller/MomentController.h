#ifndef KSANA_UI_MOMENT_CONTROLLER_H
#define KSANA_UI_MOMENT_CONTROLLER_H

#include "model/ArtifactListModel.h"
#include "model/MomentListModel.h"

#include <ksana/core/moment.h>

#include <QFutureWatcher>
#include <QObject>

class MomentController : public QObject {
    Q_OBJECT
    Q_PROPERTY(MomentListModel* momentModel READ momentModel CONSTANT)
    Q_PROPERTY(ArtifactListModel* mediaModel READ mediaModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString snsDbPath READ snsDbPath WRITE setSnsDbPath NOTIFY optionsChanged)
    Q_PROPERTY(QString mediaOutputDir READ mediaOutputDir WRITE setMediaOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(bool includeThumbnails READ includeThumbnails WRITE setIncludeThumbnails NOTIFY optionsChanged)
    Q_PROPERTY(bool includeLiveVideos READ includeLiveVideos WRITE setIncludeLiveVideos NOTIFY optionsChanged)
    Q_PROPERTY(bool allowHttpFallback READ allowHttpFallback WRITE setAllowHttpFallback NOTIFY optionsChanged)
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY optionsChanged)
    Q_PROPERTY(int postCount READ postCount NOTIFY summaryChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    explicit MomentController(QObject* parent = nullptr);
    ~MomentController() override;

    [[nodiscard]] MomentListModel* momentModel();
    [[nodiscard]] ArtifactListModel* mediaModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] QString snsDbPath() const;
    [[nodiscard]] QString mediaOutputDir() const;
    [[nodiscard]] bool includeThumbnails() const noexcept;
    [[nodiscard]] bool includeLiveVideos() const noexcept;
    [[nodiscard]] bool allowHttpFallback() const noexcept;
    [[nodiscard]] int limit() const noexcept;
    [[nodiscard]] int postCount() const noexcept;
    [[nodiscard]] QString status() const;

    void setSnsDbPath(const QString& value);
    void setMediaOutputDir(const QString& value);
    void setIncludeThumbnails(bool value);
    void setIncludeLiveVideos(bool value);
    void setAllowHttpFallback(bool value);
    void setLimit(int value);

    Q_INVOKABLE void loadMoments();
    Q_INVOKABLE void downloadMedia();
    Q_INVOKABLE void clear();
    void resetAccount(const QString& subdirectory);

    struct LoadRequest {
        QString snsDbPath;
        int limit = 50;
    };

    struct LoadResult {
        QVector<MomentListEntry> entries;
        std::vector<ksana::core::moment_post> posts;
        QString status;
    };

    struct DownloadRequest {
        std::vector<ksana::core::moment_post> posts;
        QString outputDir;
        bool includeThumbnails = true;
        bool includeLiveVideos = true;
        bool allowHttpFallback = true;
    };

    struct DownloadResult {
        QVector<ArtifactListEntry> artifacts;
        QString status;
    };

signals:
    void busyChanged();
    void optionsChanged();
    void summaryChanged();
    void statusChanged();

private:
    void setBusy(bool value);
    void setStatus(QString status);
    void finishLoad(LoadResult result);
    void finishDownload(DownloadResult result);

    MomentListModel momentModel_;
    ArtifactListModel mediaModel_;
    QFutureWatcher<LoadResult>* loadWatcher_ = nullptr;
    QFutureWatcher<DownloadResult>* downloadWatcher_ = nullptr;
    std::vector<ksana::core::moment_post> posts_;
    bool busy_ = false;
    QString snsDbPath_;
    QString accountSubdirectory_;
    QString mediaOutputDir_;
    bool includeThumbnails_ = true;
    bool includeLiveVideos_ = true;
    bool allowHttpFallback_ = true;
    int limit_ = 50;
    int postCount_ = 0;
    QString status_ = QStringLiteral("Ready");
};

#endif // KSANA_UI_MOMENT_CONTROLLER_H
