#ifndef KSANA_CORE_DECRYPTOR_H
#define KSANA_CORE_DECRYPTOR_H

#include <ksana/core/key.hpp>
#include <ksana/core/output_conflict.h>
#include <ksana/core/parallel.h>

#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace ksana::core {

struct database_decrypt_options {
  // Worker policy (see resolve_parallel_workers): 0 selects automatically for
  // large databases, 1 decrypts on the calling thread only (default, unchanged
  // behavior). Page-level parallelism is applied only when the database has
  // enough pages to amortize worker startup.
  std::size_t max_workers = 1;
  // Per-worker read/write chunk size. Pages are read and written in whole
  // buffers of this size instead of one page at a time.
  std::size_t io_buffer_bytes = 1024 * 1024;
  // Main-file pages written, not a commit notification. Callbacks are
  // serialized, may run on worker threads and must not throw.
  std::function<void(std::size_t completed_pages, std::size_t total_pages)> on_progress;
  // When set, page decryption, WAL merging and quick_check stop at the next
  // check point and throw operation_cancelled. A partially written output file
  // is removed before the exception leaves this module.
  const cancellation_token* cancel = nullptr;
};

struct database_wal_merge_result {
  bool wal_found = false;
  bool wal_applied = false;
  bool wal_skipped = false;
  bool wal_rolled_back = false;
  std::size_t frames_applied = 0;
  std::size_t transactions_applied = 0;
};

// Decrypting different databases into different output paths is independent
// and safe to run concurrently from multiple threads. Each call keeps its own
// file handles, cipher contexts and SQLite handles.
void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key);

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate);

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key,
  const database_decrypt_options& options);

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate,
  const database_decrypt_options& options);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key,
  const database_decrypt_options& options);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate,
  const database_decrypt_options& options);

struct database_decrypt_target {
  std::filesystem::path encrypted_db_path;
  std::filesystem::path output_db_path;
};

enum class database_decrypt_state {
  decrypted,
  no_valid_key,
  failed,
  not_processed,
};

// Stable failure category for callers and UI. Never derived from raw error text.
enum class database_decrypt_failure {
  none,
  no_valid_key,
  input_invalid,
  verification_failed,
  output_in_use,
  write_failed,
  processing_failed,
};

struct database_decrypt_outcome {
  database_decrypt_state state = database_decrypt_state::not_processed;
  database_decrypt_failure failure = database_decrypt_failure::none;
  database_wal_merge_result wal;
  // Technical failure detail for logs and callers; never shown in UI raw.
  std::string error;
};

struct database_decrypt_batch_options {
  // Worker policy across targets (see resolve_parallel_workers): 0 = automatic
  // (targets in parallel, or pages in parallel when there is one target),
  // 1 = strictly sequential, N = at most N workers.
  std::size_t max_workers = 1;
  // With a single target, page-level parallelism may use the worker budget.
  // Multi-target batches keep each target single-threaded so the two levels
  // of threads never run at once.
  bool parallelize_pages_within_target = true;
  std::size_t io_buffer_bytes = 1024 * 1024;
  // Pages actually written across all targets, including work later discarded.
  // Skipped/failed inputs can leave this below the total. Only the result
  // indicates completion. Callbacks are serialized and must not throw.
  std::function<void(std::size_t completed_pages, std::size_t total_pages)> on_progress;
  const cancellation_token* cancel = nullptr;
};

struct database_decrypt_batch_result {
  // Aligned with the input targets. Targets that were not started because of
  // cancellation remain not_processed.
  std::vector<database_decrypt_outcome> targets;
  bool cancelled = false;
};

// Inputs and outputs (including SQLite sidecars) must not overlap. Invalid
// plans throw before writing. Valid targets publish independently; cancellation
// preserves existing files for unfinished targets and returns partial results.
// A target whose output is locked by another operation fails with
// failure == output_in_use instead of aborting the batch.
database_decrypt_batch_result decrypt_database_batch(
  const std::vector<database_decrypt_target>& targets,
  const std::vector<key_candidate>& candidates,
  const database_decrypt_batch_options& options = {});

} // namespace ksana::core

#endif // KSANA_CORE_DECRYPTOR_H
