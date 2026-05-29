#ifndef KSANA_CORE_DATABASE_SNAPSHOT_H
#define KSANA_CORE_DATABASE_SNAPSHOT_H

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace ksana::core {

struct database_snapshot_target {
  std::filesystem::path source_path;
  std::filesystem::path snapshot_path;
};

struct database_snapshot_copy_options {
  int delay_after_database_ms = 0;
  std::optional<std::size_t> rate_limit_mib;
};

enum class database_snapshot_artifact_type {
  database,
  wal,
  shm,
};

struct database_snapshot_artifact {
  database_snapshot_artifact_type type = database_snapshot_artifact_type::database;
  std::filesystem::path path;
};

std::filesystem::path database_sidecar_path(
  const std::filesystem::path& db_path, std::string_view suffix);

std::filesystem::path indexed_database_snapshot_path(const std::filesystem::path& snapshot_root,
  std::size_t index,
  const std::filesystem::path& source_path);

std::vector<database_snapshot_target> make_database_snapshot_targets(
  const std::vector<std::filesystem::path>& source_paths,
  const std::filesystem::path& snapshot_root);

std::vector<database_snapshot_artifact> create_database_snapshots(
  const std::vector<database_snapshot_target>& targets,
  const database_snapshot_copy_options& options = {});

} // namespace ksana::core

#endif // KSANA_CORE_DATABASE_SNAPSHOT_H
