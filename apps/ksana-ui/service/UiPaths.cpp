#include "service/UiPaths.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace ksana::ui {

QString pathToQString(const std::filesystem::path& path)
{
#ifdef _WIN32
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromUtf8(path.u8string());
#endif
}

std::filesystem::path qStringToPath(const QString& path)
{
#ifdef _WIN32
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(path.toStdString());
#endif
}

QString localPathFromUrl(const QUrl& url)
{
    return QDir::fromNativeSeparators(url.isLocalFile() ? url.toLocalFile() : url.toString());
}

QString defaultWorkspaceOutputPath()
{
    const auto documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const auto base = documents.isEmpty() ? QDir::homePath() : documents;
    return QDir::fromNativeSeparators(QDir(base).filePath(QStringLiteral("ksana-output")));
}

QString defaultWorkspacePath(const QString& leafName)
{
    return QDir::fromNativeSeparators(QDir(defaultWorkspaceOutputPath()).filePath(leafName));
}

QString accountDirectory(const QString& root, const QString& defaultLeaf, const QString& subdirectory)
{
    const auto base = root.trimmed().isEmpty() ? defaultWorkspacePath(defaultLeaf) : root.trimmed();
    return subdirectory.isEmpty() ? base : QDir(base).filePath(subdirectory);
}

QString fileNameFromPath(const QString& path)
{
    return QFileInfo(path).fileName();
}

QString absoluteCleanPath(const QString& path)
{
    return QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
}

bool isPathInsideDirectory(const QString& path, const QString& directory)
{
    const auto cleanPath = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    const auto cleanDirectory = QDir::cleanPath(QFileInfo(directory).absoluteFilePath());
    return cleanPath == cleanDirectory
        || cleanPath.startsWith(cleanDirectory + QLatin1Char('/'), Qt::CaseInsensitive);
}

} // namespace ksana::ui
