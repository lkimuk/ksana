#ifndef KSANA_EXPERIMENTAL_BRIDGE_STATE_H
#define KSANA_EXPERIMENTAL_BRIDGE_STATE_H

#include "bridge_router.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct sqlite3;

namespace ksana::bridge {

struct pending_delivery {
  std::string identity;
  std::string source_room;
  std::string target_room;
  std::string content;
  int attempts = 0;
};

class bridge_state {
public:
  explicit bridge_state(const std::filesystem::path& path);
  bridge_state(const bridge_state&) = delete;
  bridge_state& operator=(const bridge_state&) = delete;
  ~bridge_state();

  [[nodiscard]] bool source_initialized(const std::string& source_key) const;
  void mark_source_initialized(const std::string& source_key);

  bool observe(const route_decision& decision,
    const ksana::core::chat_message& message,
    bool baseline);

  [[nodiscard]] std::vector<pending_delivery> pending(std::size_t limit) const;
  void mark_delivered(const std::string& identity, std::string_view detail = {});
  void mark_failed(const std::string& identity, std::string_view error);

private:
  sqlite3* db_ = nullptr;
};

} // namespace ksana::bridge

#endif
