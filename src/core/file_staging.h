#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace ksana::core::detail {

class owned_directory {
public:
  explicit owned_directory(const std::filesystem::path& parent);
  ~owned_directory();
  owned_directory(const owned_directory&) = delete;
  owned_directory& operator=(const owned_directory&) = delete;

  const std::filesystem::path& path() const noexcept { return path_; }
  void preserve() noexcept { cleanup_ = false; }

private:
  std::filesystem::path path_;
  bool cleanup_ = true;
};

// Named, reference-counted lock on a destination path. Works across processes
// (Windows named mutex, hidden lock file elsewhere) and re-entrantly counts
// concurrent holders inside one process so a second holder fails immediately
// instead of blocking on itself. Released on destruction.
class output_lock {
public:
  explicit output_lock(const std::filesystem::path& destination);
  ~output_lock();
  output_lock(const output_lock&) = delete;
  output_lock& operator=(const output_lock&) = delete;

private:
  std::string name_;
  void* handle_ = nullptr;
  bool local_only_ = false;
};

class file_plan {
public:
  void add_input(const std::filesystem::path& path);
  void add_output(const std::filesystem::path& path);
  void validate() const;

  // Acquires exclusive locks for all outputs that are real files or reserved
  // paths. Throws output_conflict if any is held elsewhere. Lock order is
  // sorted so two overlapping plans cannot deadlock.
  std::vector<std::unique_ptr<output_lock>> lock_outputs() const;

private:
  std::vector<std::filesystem::path> inputs_;
  std::vector<std::filesystem::path> outputs_;
};

// Locks an arbitrary set of already-normalized output paths in sorted order.
std::vector<std::unique_ptr<output_lock>> lock_output_paths(
  const std::vector<std::filesystem::path>& outputs);

// Staging in the destination directory keeps publication on the same volume.
class staged_file {
public:
  explicit staged_file(const std::filesystem::path& destination);
  const std::filesystem::path& path() const noexcept { return staged_; }
  void publish();
  void publish_snapshot();

  // Test hook: called as f(step) before each rename inside publish paths.
  // Returning false throws a simulated filesystem_error from that step, which
  // exercises the rollback branch without needing real disk failures.
  using publish_observer = std::function<bool(int step)>;
  void set_publish_observer(publish_observer observer) { observer_ = std::move(observer); }

private:
  std::filesystem::path destination_;
  owned_directory directory_;
  std::filesystem::path staged_;
  publish_observer observer_;
};

} // namespace ksana::core::detail
