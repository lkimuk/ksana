#include <ksana/core/database_snapshot.h>

#include "file_staging.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace ksana::core {
namespace {

std::string snapshot_prefix(std::size_t index) {
  std::ostringstream output;
  output << std::setw(4) << std::setfill('0') << (index + 1) << '_';
  return output.str();
}

void copy_file_with_optional_rate_limit(const std::filesystem::path& source,
  const std::filesystem::path& destination,
  const database_snapshot_copy_options& options) {
  if (!options.rate_limit_mib) {
    std::filesystem::copy_file(
      source, destination, std::filesystem::copy_options::overwrite_existing);
    return;
  }

  std::ifstream input(source, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open snapshot source: " + source.string());
  }
  std::ofstream output(destination, std::ios::binary | std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to open snapshot destination: " + destination.string());
  }

  constexpr std::size_t buffer_size = 1024 * 1024;
  const auto bytes_per_second = static_cast<double>(*options.rate_limit_mib) * 1024.0 * 1024.0;
  std::vector<char> buffer(buffer_size);
  std::uintmax_t copied = 0;
  const auto started_at = std::chrono::steady_clock::now();

  while (input) {
    if (options.cancel != nullptr && options.cancel->is_requested()) {
      throw operation_cancelled();
    }
    input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto read_count = input.gcount();
    if (read_count <= 0) {
      break;
    }

    output.write(buffer.data(), read_count);
    if (!output) {
      throw std::runtime_error("failed while writing snapshot: " + destination.string());
    }

    copied += static_cast<std::uintmax_t>(read_count);
    const auto expected_elapsed =
      std::chrono::duration<double>(static_cast<double>(copied) / bytes_per_second);
    const auto actual_elapsed = std::chrono::steady_clock::now() - started_at;
    if (actual_elapsed < expected_elapsed) {
      std::this_thread::sleep_for(expected_elapsed - actual_elapsed);
    }
  }

  if (!input.eof()) {
    throw std::runtime_error("failed while reading snapshot source: " + source.string());
  }
  output.close();
  if (!output) {
    throw std::runtime_error("failed while closing snapshot destination: " + destination.string());
  }
}

bool copy_if_exists(const std::filesystem::path& source,
  const std::filesystem::path& destination,
  const database_snapshot_copy_options& options) {
  if (!std::filesystem::exists(source)) {
    return false;
  }
  copy_file_with_optional_rate_limit(source, destination, options);
  return true;
}

} // namespace

std::filesystem::path database_sidecar_path(
  const std::filesystem::path& db_path, std::string_view suffix) {
  return std::filesystem::path(db_path.string() + std::string(suffix));
}

std::filesystem::path indexed_database_snapshot_path(const std::filesystem::path& snapshot_root,
  std::size_t index,
  const std::filesystem::path& source_path) {
  return snapshot_root / (snapshot_prefix(index) + source_path.filename().string());
}

std::vector<database_snapshot_target> make_database_snapshot_targets(
  const std::vector<std::filesystem::path>& source_paths,
  const std::filesystem::path& snapshot_root) {
  std::vector<database_snapshot_target> targets;
  targets.reserve(source_paths.size());
  for (std::size_t index = 0; index < source_paths.size(); ++index) {
    targets.push_back({.source_path = source_paths[index],
      .snapshot_path = indexed_database_snapshot_path(snapshot_root, index, source_paths[index])});
  }
  return targets;
}

std::vector<database_snapshot_artifact> create_database_snapshots(
  const std::vector<database_snapshot_target>& targets,
  const database_snapshot_copy_options& options) {
  if (targets.empty()) {
    return {};
  }

  if (options.rate_limit_mib == 0) {
    throw std::invalid_argument("snapshot rate must be positive");
  }
  detail::file_plan plan;
  for (const auto& target : targets) {
    for (const auto* suffix : {"", "-wal", "-shm", "-journal"}) {
      plan.add_input(database_sidecar_path(target.source_path, suffix));
      plan.add_output(database_sidecar_path(target.snapshot_path, suffix));
    }
  }
  plan.validate();
  auto locks = plan.lock_outputs();
  // Rate limiting and inter-database delays are per-copy controls used by
  // verification tools; keep them on a single timeline when requested.
  const bool sequential_only = options.rate_limit_mib.has_value() ||
                               options.delay_after_database_ms > 0;
  const auto workers = sequential_only
      ? std::size_t { 1 }
      : resolve_parallel_workers(options.max_workers, targets.size(), 2);
  std::vector<std::vector<database_snapshot_artifact>> per_target(targets.size());
  parallel_for(targets.size(), workers, [&](std::size_t index) {
    const auto& target = targets[index];
    auto& artifacts = per_target[index];
    detail::staged_file staged(target.snapshot_path);
    copy_file_with_optional_rate_limit(target.source_path, staged.path(), options);
    artifacts.push_back({database_snapshot_artifact_type::database, target.snapshot_path});
    const auto copy_sidecar = [&](const char* suffix, database_snapshot_artifact_type type) {
      if (options.cancel && options.cancel->is_requested()) {
        throw operation_cancelled();
      }
      if (copy_if_exists(database_sidecar_path(target.source_path, suffix),
            database_sidecar_path(staged.path(), suffix), options)) {
        artifacts.push_back({type, database_sidecar_path(target.snapshot_path, suffix)});
      }
    };
    copy_sidecar("-wal", database_snapshot_artifact_type::wal);
    copy_sidecar("-shm", database_snapshot_artifact_type::shm);
    if (options.cancel && options.cancel->is_requested()) {
      throw operation_cancelled();
    }
    staged.publish_snapshot();

    if (options.delay_after_database_ms > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(options.delay_after_database_ms));
    }
  }, options.cancel);

  std::vector<database_snapshot_artifact> artifacts;
  for (auto& items : per_target) {
    artifacts.insert(artifacts.end(),
      std::make_move_iterator(items.begin()),
      std::make_move_iterator(items.end()));
  }
  return artifacts;
}

} // namespace ksana::core
