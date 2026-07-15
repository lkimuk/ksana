#include "database_change_monitor.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>

namespace ksana::bridge {
namespace {

std::wstring lower_windows_name(std::wstring value) {
  std::ranges::transform(value, value.begin(), [](wchar_t ch) {
    return static_cast<wchar_t>(std::towlower(ch));
  });
  return value;
}

std::filesystem::path normalized_absolute(const std::filesystem::path& path) {
  std::error_code error;
  const auto absolute = std::filesystem::absolute(path, error);
  return (error ? path : absolute).lexically_normal();
}

class win_handle {
public:
  explicit win_handle(HANDLE value = nullptr) : value_(value) {}
  ~win_handle() { reset(); }

  win_handle(const win_handle&) = delete;
  win_handle& operator=(const win_handle&) = delete;

  win_handle(win_handle&& other) noexcept : value_(std::exchange(other.value_, nullptr)) {}
  win_handle& operator=(win_handle&& other) noexcept {
    if (this != &other) {
      reset(std::exchange(other.value_, nullptr));
    }
    return *this;
  }

  [[nodiscard]] HANDLE get() const noexcept { return value_; }
  [[nodiscard]] bool valid() const noexcept {
    return value_ != nullptr && value_ != INVALID_HANDLE_VALUE;
  }

  void reset(HANDLE value = nullptr) noexcept {
    if (valid()) {
      CloseHandle(value_);
    }
    value_ = value;
  }

private:
  HANDLE value_ = nullptr;
};

struct directory_registration {
  std::filesystem::path path;
  std::map<std::wstring, std::set<std::size_t>> watched_names;
};

struct directory_watch {
  explicit directory_watch(directory_registration registration)
    : path(std::move(registration.path)),
      watched_names(std::move(registration.watched_names)),
      buffer(64 * 1024) {}

  std::filesystem::path path;
  std::map<std::wstring, std::set<std::size_t>> watched_names;
  win_handle directory;
  win_handle event;
  OVERLAPPED overlapped {};
  std::vector<std::byte> buffer;
  bool armed = false;
};

std::vector<directory_registration> group_databases(
  const std::vector<std::filesystem::path>& databases) {
  std::map<std::wstring, directory_registration> grouped;
  for (std::size_t index = 0; index < databases.size(); ++index) {
    const auto database = normalized_absolute(databases[index]);
    const auto directory = database.parent_path();
    const auto key = lower_windows_name(directory.wstring());
    auto [position, inserted] = grouped.try_emplace(key);
    if (inserted) {
      position->second.path = directory;
    }

    const auto filename = lower_windows_name(database.filename().wstring());
    position->second.watched_names[filename].insert(index);
    position->second.watched_names[filename + L"-wal"].insert(index);
    position->second.watched_names[filename + L"-shm"].insert(index);
  }

  std::vector<directory_registration> result;
  result.reserve(grouped.size());
  for (auto& [_, registration] : grouped) {
    result.push_back(std::move(registration));
  }
  return result;
}

} // namespace

struct database_change_monitor::impl {
  explicit impl(const std::vector<std::filesystem::path>& databases)
    : stop_event(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {
    if (!stop_event.valid()) {
      return;
    }

    auto registrations = group_databases(databases);
    if (registrations.size() >= MAXIMUM_WAIT_OBJECTS) {
      throw std::runtime_error("too many message database directories to monitor");
    }

    for (auto& registration : registrations) {
      auto watch = std::make_unique<directory_watch>(std::move(registration));
      watch->directory.reset(CreateFileW(watch->path.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        nullptr));
      watch->event.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
      if (!watch->directory.valid() || !watch->event.valid() || !arm(*watch)) {
        continue;
      }
      watches.push_back(std::move(watch));
    }

    if (!watches.empty()) {
      running = true;
      worker = std::thread([this] { run(); });
    }
  }

  ~impl() {
    running = false;
    if (stop_event.valid()) {
      SetEvent(stop_event.get());
    }
    for (const auto& watch : watches) {
      if (watch->directory.valid() && watch->armed) {
        CancelIoEx(watch->directory.get(), &watch->overlapped);
      }
    }
    if (worker.joinable()) {
      worker.join();
    }
    condition.notify_all();
  }

  bool arm(directory_watch& watch) {
    ResetEvent(watch.event.get());
    std::memset(&watch.overlapped, 0, sizeof(watch.overlapped));
    watch.overlapped.hEvent = watch.event.get();
    const BOOL ok = ReadDirectoryChangesW(watch.directory.get(),
      watch.buffer.data(),
      static_cast<DWORD>(watch.buffer.size()),
      FALSE,
      FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE |
        FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_CREATION,
      nullptr,
      &watch.overlapped,
      nullptr);
    watch.armed = ok != FALSE;
    return watch.armed;
  }

  void mark_all(const directory_watch& watch) {
    std::lock_guard lock(mutex);
    for (const auto& [_, indices] : watch.watched_names) {
      pending_indices.insert(indices.begin(), indices.end());
    }
    condition.notify_all();
  }

  void process_notification(directory_watch& watch, DWORD byte_count) {
    if (byte_count == 0) {
      mark_all(watch);
      return;
    }

    std::set<std::size_t> changed;
    std::size_t offset = 0;
    while (offset + sizeof(FILE_NOTIFY_INFORMATION) <= byte_count) {
      const auto* notification = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(
        watch.buffer.data() + offset);
      const std::wstring filename(notification->FileName,
        notification->FileNameLength / sizeof(wchar_t));
      const auto found = watch.watched_names.find(lower_windows_name(filename));
      if (found != watch.watched_names.end()) {
        changed.insert(found->second.begin(), found->second.end());
      }
      if (notification->NextEntryOffset == 0) {
        break;
      }
      offset += notification->NextEntryOffset;
    }

    if (!changed.empty()) {
      std::lock_guard lock(mutex);
      pending_indices.insert(changed.begin(), changed.end());
      condition.notify_all();
    }
  }

  void run() {
    std::vector<HANDLE> events;
    events.reserve(watches.size() + 1);
    events.push_back(stop_event.get());
    for (const auto& watch : watches) {
      events.push_back(watch->event.get());
    }

    while (running.load()) {
      const DWORD wait_result = WaitForMultipleObjects(
        static_cast<DWORD>(events.size()), events.data(), FALSE, INFINITE);
      if (wait_result == WAIT_OBJECT_0 || wait_result == WAIT_FAILED) {
        break;
      }
      if (wait_result < WAIT_OBJECT_0 + 1 ||
          wait_result >= WAIT_OBJECT_0 + events.size()) {
        continue;
      }

      auto& watch = *watches[wait_result - WAIT_OBJECT_0 - 1];
      DWORD bytes = 0;
      const BOOL completed = GetOverlappedResult(
        watch.directory.get(), &watch.overlapped, &bytes, FALSE);
      watch.armed = false;
      if (completed) {
        process_notification(watch, bytes);
      } else if (GetLastError() != ERROR_OPERATION_ABORTED) {
        mark_all(watch);
      }

      if (running.load() && !arm(watch)) {
        mark_all(watch);
      }
    }
  }

  std::vector<std::size_t> wait_for_changes(std::chrono::milliseconds timeout) {
    std::unique_lock lock(mutex);
    condition.wait_for(lock, timeout, [this] { return !pending_indices.empty(); });
    std::vector<std::size_t> result(pending_indices.begin(), pending_indices.end());
    pending_indices.clear();
    return result;
  }

  win_handle stop_event;
  std::vector<std::unique_ptr<directory_watch>> watches;
  std::thread worker;
  std::mutex mutex;
  std::condition_variable condition;
  std::set<std::size_t> pending_indices;
  std::atomic_bool running = false;
};

database_change_monitor::database_change_monitor(
  const std::vector<std::filesystem::path>& databases)
  : impl_(std::make_unique<impl>(databases)) {}

database_change_monitor::~database_change_monitor() = default;

bool database_change_monitor::active() const noexcept {
  return impl_ != nullptr && impl_->running.load();
}

std::size_t database_change_monitor::watched_directory_count() const noexcept {
  return impl_ == nullptr ? 0 : impl_->watches.size();
}

std::vector<std::size_t> database_change_monitor::wait_for_changes(
  std::chrono::milliseconds timeout) {
  return impl_->wait_for_changes(timeout);
}

} // namespace ksana::bridge
