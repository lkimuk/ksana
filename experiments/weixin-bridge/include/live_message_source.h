#ifndef KSANA_EXPERIMENTAL_LIVE_MESSAGE_SOURCE_H
#define KSANA_EXPERIMENTAL_LIVE_MESSAGE_SOURCE_H

#include <ksana/core/key.hpp>
#include <ksana/core/message.h>

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace ksana::bridge {

class live_message_source {
public:
  live_message_source(std::filesystem::path message_database,
    const std::filesystem::path& key_cache,
    std::filesystem::path work_dir,
    std::string self_username,
    std::size_t source_index);

  [[nodiscard]] const std::filesystem::path& database_path() const noexcept;
  [[nodiscard]] std::string source_key() const;

  bool changed();
  std::vector<ksana::core::chat_message> scan();

private:
  struct stamp;
  [[nodiscard]] stamp current_stamp() const;
  void refresh_snapshot() const;

  std::filesystem::path message_database_;
  std::filesystem::path snapshot_database_;
  std::filesystem::path decrypted_database_;
  std::string self_username_;
  ksana::key_candidate key_;
  std::shared_ptr<stamp> stamp_;
};

} // namespace ksana::bridge

#endif
