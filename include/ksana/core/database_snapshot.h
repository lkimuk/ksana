#ifndef KSANA_CORE_DATABASE_SNAPSHOT_H
#define KSANA_CORE_DATABASE_SNAPSHOT_H

#include <ksana/core/output_conflict.h>
#include <ksana/core/parallel.h>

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
  // Worker policy (see resolve_parallel_workers): 0 selects automatically,
  // 1 copies sequentially (default). Rate limiting or a non-zero delay always
  // forces sequential copies to keep their timeline. Artifact order is always
  // the target order, database then wal then shm.
  std::size_t max_workers = 1;
  // When set, copies stop between buffers and targets and throw
  // operation_cancelled. An in-progress copy_file call finishes first.
  const cancellation_token* cancel = nullptr;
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

// Output paths (including sidecars) must be exclusive to this call. Each
// database and its WAL/SHM are published together after copying; sidecars
// left by a previous output are removed with the replaced group. Cancellation
// can leave earlier complete groups in place. Results follow target order.
std::vector<database_snapshot_artifact> create_database_snapshots(
  const std::vector<database_snapshot_target>& targets,
  const database_snapshot_copy_options& options = {});

} // namespace ksana::core

#endif // KSANA_CORE_DATABASE_SNAPSHOT_H
