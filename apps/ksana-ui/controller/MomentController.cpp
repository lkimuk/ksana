#include "controller/MomentController.h"

#include "service/UiPaths.h"

#include <QDateTime>
#include <QDir>
#include <QtConcurrent>

#include <algorithm>
#include <utility>

namespace {

QString seconds_to_text(std::int64_t seconds)
{
    if (seconds <= 0) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(seconds).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

QString download_kind_name(ksana::core::moment_media_download_kind kind)
{
    switch (kind) {
    case ksana::core::moment_media_download_kind::media:
        return QStringLiteral("media");
    case ksana::core::moment_media_download_kind::thumbnail:
        return QStringLiteral("thumbnail");
    case ksana::core::moment_media_download_kind::live_video:
        return QStringLiteral("live video");
    }
    return QStringLiteral("media");
}

QString download_status_name(ksana::core::moment_media_download_status status)
{
    switch (status) {
    case ksana::core::moment_media_download_status::downloaded:
        return QStringLiteral("downloaded");
    case ksana::core::moment_media_download_status::skipped_existing:
        return QStringLiteral("skipped");
    case ksana::core::moment_media_download_status::failed:
        return QStringLiteral("failed");
    }
    return QStringLiteral("failed");
}

MomentController::LoadResult load_moments_worker(MomentController::LoadRequest request)
{
    MomentController::LoadResult result;
    if (request.snsDbPath.trimmed().isEmpty()) {
        result.status = QStringLiteral("Choose a decrypted sns sqlite first");
        return result;
    }
    try {
        ksana::core::moment_export_options options;
        options.sns_db_path = ksana::ui::qStringToPath(request.snsDbPath);
        options.limit = static_cast<std::size_t>(std::max(1, request.limit));
        result.posts = ksana::core::export_moments(options);
        for (const auto& post : result.posts) {
            MomentListEntry entry;
            entry.id = QString::fromStdString(post.id);
            entry.username = QString::fromStdString(post.username);
            entry.nickname = QString::fromStdString(post.nickname);
            entry.content = QString::fromStdString(post.content_desc);
            if (entry.content.isEmpty()) {
                entry.content = QString::fromStdString(post.link_title);
            }
            entry.createTime = seconds_to_text(post.create_time);
            entry.type = post.type;
            entry.mediaCount = static_cast<int>(post.media.size());
            entry.likeCount = static_cast<int>(post.likes.size());
            entry.commentCount = static_cast<int>(post.comments.size());
            if (post.location) {
                entry.location = QString::fromStdString(post.location->poi_name.empty()
                        ? post.location->city
                        : post.location->poi_name);
            }
            result.entries.push_back(std::move(entry));
        }
        result.status = QStringLiteral("Loaded %1 moment post(s)").arg(result.entries.size());
    }
    catch (const std::exception& error) {
        result.status = QStringLiteral("Moment export failed: ") + QString::fromUtf8(error.what());
    }
    return result;
}

MomentController::DownloadResult download_moment_media_worker(MomentController::DownloadRequest request)
{
    MomentController::DownloadResult result;
    if (request.posts.empty()) {
        result.status = QStringLiteral("Load moments before downloading media");
        return result;
    }

    ksana::core::moment_media_download_options options;
    options.output_dir = ksana::ui::qStringToPath(request.outputDir);
    options.include_thumbnails = request.includeThumbnails;
    options.include_live_videos = request.includeLiveVideos;
    options.allow_insecure_http_fallback = request.allowHttpFallback;

    std::size_t failures = 0;
    std::size_t results = 0;
    for (const auto& post : request.posts) {
        const auto downloads = ksana::core::download_moment_media(post, options);
        for (const auto& download : downloads) {
            ++results;
            if (download.status == ksana::core::moment_media_download_status::failed) {
                ++failures;
            }
            result.artifacts.push_back({
                .kind = download_kind_name(download.kind),
                .path = ksana::ui::pathToQString(download.path),
                .detail = download_status_name(download.status)
                    + (download.error.empty() ? QString() : QStringLiteral(": ") + QString::fromStdString(download.error)),
                .level = download.status == ksana::core::moment_media_download_status::failed
                    ? QStringLiteral("high")
                    : QStringLiteral("medium"),
            });
        }
    }
    result.status = QStringLiteral("Media results: %1, failures: %2").arg(results).arg(failures);
    return result;
}

} // namespace

MomentController::MomentController(QObject* parent)
    : QObject(parent)
    , mediaOutputDir_(ksana::ui::defaultWorkspacePath(QStringLiteral("moment-media")))
{
}

MomentController::~MomentController()
{
    if (loadWatcher_) {
        loadWatcher_->cancel();
        loadWatcher_->waitForFinished();
    }
    if (downloadWatcher_) {
        downloadWatcher_->cancel();
        downloadWatcher_->waitForFinished();
    }
}

MomentListModel* MomentController::momentModel() { return &momentModel_; }
ArtifactListModel* MomentController::mediaModel() { return &mediaModel_; }
bool MomentController::busy() const noexcept { return busy_; }
QString MomentController::snsDbPath() const { return snsDbPath_; }
QString MomentController::mediaOutputDir() const { return mediaOutputDir_; }
bool MomentController::includeThumbnails() const noexcept { return includeThumbnails_; }
bool MomentController::includeLiveVideos() const noexcept { return includeLiveVideos_; }
bool MomentController::allowHttpFallback() const noexcept { return allowHttpFallback_; }
int MomentController::limit() const noexcept { return limit_; }
int MomentController::postCount() const noexcept { return postCount_; }
QString MomentController::status() const { return status_; }

void MomentController::setSnsDbPath(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (snsDbPath_ == normalized) {
        return;
    }
    snsDbPath_ = normalized;
    emit optionsChanged();
}

void MomentController::setMediaOutputDir(const QString& value)
{
    const auto normalized = QDir::fromNativeSeparators(value);
    if (mediaOutputDir_ == normalized) {
        return;
    }
    mediaOutputDir_ = normalized;
    emit optionsChanged();
}

void MomentController::setIncludeThumbnails(bool value)
{
    if (includeThumbnails_ == value) {
        return;
    }
    includeThumbnails_ = value;
    emit optionsChanged();
}

void MomentController::setIncludeLiveVideos(bool value)
{
    if (includeLiveVideos_ == value) {
        return;
    }
    includeLiveVideos_ = value;
    emit optionsChanged();
}

void MomentController::setAllowHttpFallback(bool value)
{
    if (allowHttpFallback_ == value) {
        return;
    }
    allowHttpFallback_ = value;
    emit optionsChanged();
}

void MomentController::setLimit(int value)
{
    const int normalized = std::max(1, value);
    if (limit_ == normalized) {
        return;
    }
    limit_ = normalized;
    emit optionsChanged();
}

void MomentController::loadMoments()
{
    if (busy_) {
        return;
    }
    setBusy(true);
    setStatus(QStringLiteral("Loading moments"));
    LoadRequest request{.snsDbPath = snsDbPath_, .limit = limit_};
    loadWatcher_ = new QFutureWatcher<LoadResult>(this);
    connect(loadWatcher_, &QFutureWatcher<LoadResult>::finished, this, [this]() {
        auto result = loadWatcher_->result();
        loadWatcher_->deleteLater();
        loadWatcher_ = nullptr;
        finishLoad(std::move(result));
    });
    loadWatcher_->setFuture(QtConcurrent::run(load_moments_worker, std::move(request)));
}

void MomentController::downloadMedia()
{
    if (busy_) {
        return;
    }
    setBusy(true);
    setStatus(QStringLiteral("Downloading moment media"));
    DownloadRequest request{
        .posts = posts_,
        .outputDir = ksana::ui::accountDirectory(mediaOutputDir_, QStringLiteral("moment-media"), accountSubdirectory_),
        .includeThumbnails = includeThumbnails_,
        .includeLiveVideos = includeLiveVideos_,
        .allowHttpFallback = allowHttpFallback_,
    };
    downloadWatcher_ = new QFutureWatcher<DownloadResult>(this);
    connect(downloadWatcher_, &QFutureWatcher<DownloadResult>::finished, this, [this]() {
        auto result = downloadWatcher_->result();
        downloadWatcher_->deleteLater();
        downloadWatcher_ = nullptr;
        finishDownload(std::move(result));
    });
    downloadWatcher_->setFuture(QtConcurrent::run(download_moment_media_worker, std::move(request)));
}

void MomentController::resetAccount(const QString& subdirectory)
{
    clear();
    accountSubdirectory_ = subdirectory;
    setSnsDbPath({});
}

void MomentController::clear()
{
    if (busy_) {
        return;
    }
    posts_.clear();
    momentModel_.clear();
    mediaModel_.clear();
    postCount_ = 0;
    setStatus(QStringLiteral("Ready"));
    emit summaryChanged();
}

void MomentController::setBusy(bool value)
{
    if (busy_ == value) {
        return;
    }
    busy_ = value;
    emit busyChanged();
}

void MomentController::setStatus(QString status)
{
    if (status_ == status) {
        return;
    }
    status_ = std::move(status);
    emit statusChanged();
}

void MomentController::finishLoad(LoadResult result)
{
    setBusy(false);
    posts_ = std::move(result.posts);
    postCount_ = result.entries.size();
    momentModel_.setEntries(std::move(result.entries));
    setStatus(std::move(result.status));
    emit summaryChanged();
}

void MomentController::finishDownload(DownloadResult result)
{
    setBusy(false);
    mediaModel_.setEntries(std::move(result.artifacts));
    setStatus(std::move(result.status));
}
