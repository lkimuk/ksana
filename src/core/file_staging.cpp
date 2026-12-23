#include "file_staging.h"

#include <ksana/core/output_conflict.h>

#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace ksana::core::detail {
namespace fs = std::filesystem;
namespace {

struct path_less {
  bool operator()(const fs::path& a, const fs::path& b) const {
#ifdef _WIN32
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_LESS_THAN;
#else
    return a < b;
#endif
  }
};

fs::path normalized(const fs::path& path) {
  if (path.empty() || !path.has_filename() || path.filename() == "." || path.filename() == "..") {
    throw std::invalid_argument("expected a file path");
  }
#ifdef _WIN32
  for (const auto& part : path.relative_path()) {
    if (part != "." && part != ".." && !part.empty() &&
        (part.native().find(L':') != std::wstring::npos ||
         part.native().back() == L'.' || part.native().back() == L' ')) {
      throw std::invalid_argument("ambiguous file path");
    }
  }
#endif
  return fs::weakly_canonical(fs::absolute(path)).make_preferred();
}

void check_destination(const fs::path& path) {
  const auto status = fs::symlink_status(path);
  if (fs::exists(status) && !fs::is_regular_file(status)) {
    throw std::invalid_argument("destination is not a regular file");
  }
}

fs::path sibling(const fs::path& path, const char* suffix) {
  auto result = path;
  result += suffix;
  return result;
}

// Rejects same-path re-acquisition even from the same thread (a Windows named
// mutex would otherwise be recursively re-entrant and hide a bug).
std::mutex& held_mutex() {
  static std::mutex mutex;
  return mutex;
}

std::set<std::string>& held_names() {
  static std::set<std::string> names;
  return names;
}

std::string lock_name_for(const fs::path& destination) {
  const std::string normalized_path = normalized(destination).generic_string();
  std::uint64_t hash = 14695981039346656037ull;
  for (const unsigned char byte : normalized_path) {
    hash ^= byte;
    hash *= 1099511628211ull;
  }
  char buffer[32];
  std::snprintf(buffer, sizeof buffer, "%016llx", static_cast<unsigned long long>(hash));
  return std::string("ksana-output-") + buffer;
}

// Test hook: publish()/publish_snapshot() call this before each forward rename.
// Throwing from the hook unwinds through the real rollback path.
bool run_observer(staged_file::publish_observer& observer, int step, const fs::path& path) {
  if (!observer) {
    return true;
  }
  if (!observer(step)) {
    throw fs::filesystem_error("simulated publish failure", path,
      std::make_error_code(std::errc::io_error));
  }
  return true;
}

} // namespace

output_lock::output_lock(const fs::path& destination)
    : name_(lock_name_for(destination)) {
  {
    std::lock_guard guard(held_mutex());
    if (!held_names().insert(name_).second) {
      throw output_conflict();
    }
  }
#ifdef _WIN32
  const std::wstring wide(name_.begin(), name_.end());
  handle_ = CreateMutexW(nullptr, FALSE, wide.c_str());
  if (handle_ == nullptr) {
    std::lock_guard guard(held_mutex());
    held_names().erase(name_);
    throw std::system_error(static_cast<int>(GetLastError()), std::system_category(),
      "create output lock");
  }
  const DWORD state = WaitForSingleObject(handle_, 0);
  if (state != WAIT_OBJECT_0 && state != WAIT_ABANDONED) {
    CloseHandle(handle_);
    handle_ = nullptr;
    std::lock_guard guard(held_mutex());
    held_names().erase(name_);
    throw output_conflict();
  }
#else
  const auto lock_dir = fs::temp_directory_path() / "ksana-locks";
  std::error_code error;
  fs::create_directories(lock_dir, error);
  const auto lock_path = lock_dir / (name_ + ".lock");
  const int fd = ::open(lock_path.c_str(), O_CREAT | O_RDWR, 0600);
  if (fd < 0) {
    std::lock_guard guard(held_mutex());
    held_names().erase(name_);
    throw std::system_error(errno, std::generic_category(), "open output lock");
  }
  if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
    ::close(fd);
    std::lock_guard guard(held_mutex());
    held_names().erase(name_);
    throw output_conflict();
  }
  handle_ = reinterpret_cast<void*>(static_cast<std::intptr_t>(fd));
#endif
}

output_lock::~output_lock() {
#ifdef _WIN32
  if (handle_ != nullptr) {
    ReleaseMutex(static_cast<HANDLE>(handle_));
    CloseHandle(static_cast<HANDLE>(handle_));
  }
#else
  if (handle_ != nullptr) {
    const int fd = static_cast<int>(reinterpret_cast<std::intptr_t>(handle_));
    ::flock(fd, LOCK_UN);
    ::close(fd);
  }
#endif
  std::lock_guard guard(held_mutex());
  held_names().erase(name_);
}

owned_directory::owned_directory(const fs::path& parent) {
  if (!parent.empty()) {
    fs::create_directories(parent);
  }
  std::random_device random;
  for (int attempt = 0; attempt < 32; ++attempt) {
    path_ = parent / (".ksana-" + std::to_string(random()) + "-" + std::to_string(random()));
    std::error_code error;
    if (fs::create_directory(path_, error)) {
      return;
    }
    if (error && error != std::errc::file_exists) {
      throw fs::filesystem_error("create staging directory", path_, error);
    }
  }
  throw std::runtime_error("could not reserve a unique directory");
}

owned_directory::~owned_directory() {
  if (cleanup_) {
    std::error_code ignored;
    fs::remove_all(path_, ignored);
  }
}

void file_plan::add_input(const fs::path& path) {
  inputs_.push_back(normalized(path));
}

void file_plan::add_output(const fs::path& path) {
  check_destination(path);
  outputs_.push_back(normalized(path));
}

void file_plan::validate() const {
  std::set<fs::path, path_less> paths(inputs_.begin(), inputs_.end());
  for (const auto& output : outputs_) {
    if (!paths.insert(output).second) {
      throw std::invalid_argument("conflicting input or output paths");
    }
    if (fs::exists(output) && fs::hard_link_count(output) > 1) {
      throw std::invalid_argument("destination has multiple hard links");
    }
  }
  for (const auto& output : outputs_) {
    for (auto parent = output.parent_path(); parent.has_relative_path(); parent = parent.parent_path()) {
      if (paths.contains(parent)) {
        throw std::invalid_argument("a file path is also a destination directory");
      }
    }
  }
}

std::vector<std::unique_ptr<output_lock>> file_plan::lock_outputs() const {
  return lock_output_paths(outputs_);
}

std::vector<std::unique_ptr<output_lock>> lock_output_paths(
  const std::vector<std::filesystem::path>& outputs) {
  std::set<fs::path, path_less> ordered;
  for (const auto& output : outputs) {
    ordered.insert(normalized(output));
  }
  std::vector<std::unique_ptr<output_lock>> locks;
  locks.reserve(ordered.size());
  for (const auto& output : ordered) {
    locks.push_back(std::make_unique<output_lock>(output));
  }
  return locks;
}

staged_file::staged_file(const fs::path& destination)
    : destination_(destination), directory_(destination.parent_path()),
      staged_(directory_.path() / "pending") {}

void staged_file::publish() {
  // A decrypted database is a fresh main file with no sidecars. Any sidecars
  // already next to the destination belong to the old output and must move
  // with it, so SQLite never replays an old WAL or journal against the new
  // file. They stay in the staging backup and disappear with the directory
  // once the new main file is in place.
  check_destination(destination_);
  struct member {
    fs::path target, backup;
    bool saved = false;
  };
  std::array<member, 4> files;
  std::size_t index = 0;
  for (const auto* suffix : {"", "-wal", "-shm", "-journal"}) {
    auto& file = files[index++];
    file.target = sibling(destination_, suffix);
    file.backup = sibling(directory_.path() / "previous", suffix);
    check_destination(file.target);
  }
  try {
    int step = 1;
    for (auto& file : files) {
      if (fs::exists(file.target)) {
        run_observer(observer_, step++, file.target);
        fs::rename(file.target, file.backup);
        file.saved = true;
      }
    }
    run_observer(observer_, step, destination_);
    fs::rename(staged_, destination_);
  }
  catch (...) {
    try {
      // If the new main file was installed, move it back to pending before
      // restoring the old group, so a failed publish never deletes old data.
      if (!fs::exists(staged_) && fs::exists(fs::symlink_status(destination_))) {
        fs::rename(destination_, staged_);
      }
      for (auto it = files.rbegin(); it != files.rend(); ++it) {
        if (it->saved) {
          fs::rename(it->backup, it->target);
        }
      }
    }
    catch (...) {
      directory_.preserve();
      throw;
    }
    throw;
  }
}

void staged_file::publish_snapshot() {
  // Old destination sidecars (including a rollback journal) belong to the old
  // main file. Move them with it and clean them up on success; on failure
  // restore the whole previous group.
  struct member {
    fs::path target, pending, backup;
    bool saved = false;
    bool installed = false;
  };
  std::array<member, 4> files;
  std::size_t index = 0;
  for (const auto* suffix : {"", "-wal", "-shm", "-journal"}) {
    auto& file = files[index++];
    file.target = sibling(destination_, suffix);
    file.pending = sibling(staged_, suffix);
    file.backup = sibling(directory_.path() / "previous", suffix);
    check_destination(file.target);
  }
  // Hide the old group first and install the new main file last. Never
  // observe cancellation inside this short commit/rollback section.
  try {
    int step = 1;
    for (auto& file : files) {
      if (fs::exists(file.target)) {
        run_observer(observer_, step++, file.target);
        fs::rename(file.target, file.backup);
        file.saved = true;
      }
    }
    for (auto it = files.rbegin(); it != files.rend(); ++it) {
      if (it->target == destination_ || fs::exists(it->pending)) {
        run_observer(observer_, step++, it->target);
        fs::rename(it->pending, it->target);
        it->installed = true;
      }
    }
  }
  catch (...) {
    try {
      for (auto it = files.rbegin(); it != files.rend(); ++it) {
        if (it->installed) {
          fs::rename(it->target, it->pending);
        }
        if (it->saved) {
          fs::rename(it->backup, it->target);
        }
      }
    }
    catch (...) {
      directory_.preserve();
      throw;
    }
    throw;
  }
}

} // namespace ksana::core::detail
