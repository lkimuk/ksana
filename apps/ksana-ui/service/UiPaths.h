#ifndef KSANA_UI_PATHS_H
#define KSANA_UI_PATHS_H

#include <QUrl>
#include <QString>

#include <filesystem>

namespace ksana::ui {

[[nodiscard]] QString pathToQString(const std::filesystem::path& path);
[[nodiscard]] std::filesystem::path qStringToPath(const QString& path);
[[nodiscard]] QString localPathFromUrl(const QUrl& url);
[[nodiscard]] QString defaultWorkspaceOutputPath();
[[nodiscard]] QString defaultWorkspacePath(const QString& leafName);
[[nodiscard]] QString accountDirectory(const QString& root, const QString& defaultLeaf, const QString& subdirectory);
[[nodiscard]] QString fileNameFromPath(const QString& path);
[[nodiscard]] QString absoluteCleanPath(const QString& path);
[[nodiscard]] bool isPathInsideDirectory(const QString& path, const QString& directory);

} // namespace ksana::ui

#endif // KSANA_UI_PATHS_H
