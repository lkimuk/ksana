#ifndef KSANA_EXPERIMENTAL_DATABASE_CHANGE_MONITOR_H
#define KSANA_EXPERIMENTAL_DATABASE_CHANGE_MONITOR_H

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <vector>

namespace ksana::bridge {

class database_change_monitor {
public:
  explicit database_change_monitor(const std::vector<std::filesystem::path>& databases);
  ~database_change_monitor();

  database_change_monitor(const database_change_monitor&) = delete;
  database_change_monitor& operator=(const database_change_monitor&) = delete;

  [[nodiscard]] bool active() const noexcept;
  [[nodiscard]] std::size_t watched_directory_count() const noexcept;
  std::vector<std::size_t> wait_for_changes(std::chrono::milliseconds timeout);

private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

} // namespace ksana::bridge

#endif
