#include "live_message_source.h"

#include <ksana/core/database_snapshot.h>
#include <ksana/core/decryptor.h>
#include <ksana/core/key_cache.h>
#include <ksana/core/message_exporter.h>

#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace ksana::bridge {
namespace {

struct file_stamp {
  bool exists = false;
  std::uintmax_t size = 0;
  std::filesystem::file_time_type modified{};

  bool operator==(const file_stamp&) const = default;
};

file_stamp stamp_file(const std::filesystem::path& path) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error) || error) {
    return {};
  }
  file_stamp result;
  result.exists = true;
  result.size = std::filesystem::file_size(path, error);
  error.clear();
  result.modified = std::filesystem::last_write_time(path, error);
  return result;
}

std::string source_directory_name(std::size_t index) {
  std::ostringstream output;
  output << std::setw(4) << std::setfill('0') << (index + 1);
  return output.str();
}

} // namespace

struct live_message_source::stamp {
  file_stamp database;
  file_stamp wal;

  bool operator==(const stamp&) const = default;
};

live_message_source::live_message_source(std::filesystem::path message_database,
  const std::filesystem::path& key_cache,
  std::filesystem::path work_dir,
  std::string self_username,
  std::size_t source_index)
  : message_database_(std::move(message_database)), self_username_(std::move(self_username)) {
  if (!std::filesystem::is_regular_file(message_database_)) {
    throw std::runtime_error("message database not found: " + message_database_.string());
  }

  const auto source_dir = work_dir / "sources" / source_directory_name(source_index);
  snapshot_database_ = source_dir / "snapshot" / message_database_.filename();
  decrypted_database_ = source_dir / (message_database_.filename().string() + ".sqlite");

  const ksana::core::key_cache_store cache(key_cache);
  const auto entries = cache.load();
  const auto validated = ksana::core::validate_cached_keys({message_database_}, entries);
  if (validated.candidates.empty()) {
    throw std::runtime_error("key cache has no valid entry for: " + message_database_.string() +
                             " (cache=" + key_cache.string() +
                             ", loaded_entries=" + std::to_string(entries.size()) + ")");
  }
  key_ = validated.candidates.front();
  stamp_ = std::make_shared<stamp>(current_stamp());
}

const std::filesystem::path& live_message_source::database_path() const noexcept {
  return message_database_;
}

std::string live_message_source::source_key() const {
  std::error_code error;
  const auto canonical = std::filesystem::weakly_canonical(message_database_, error);
  return (error ? message_database_ : canonical).string();
}

bool live_message_source::changed() {
  const auto value = current_stamp();
  return !(value == *stamp_);
}

std::vector<ksana::core::chat_message> live_message_source::scan() {
  const auto scanned_stamp = current_stamp();
  refresh_snapshot();
  ksana::core::decrypt_database_with_wal(snapshot_database_, decrypted_database_, key_);
  auto exported = ksana::core::export_chat_messages({
    .message_db_path = decrypted_database_,
    .self_username = self_username_,
    .limit_per_table = 500,
    .group_only = true,
  });

  std::vector<ksana::core::chat_message> messages;
  messages.reserve(exported.size());
  for (auto& item : exported) {
    messages.push_back(std::move(item.message));
  }
  std::ranges::sort(messages, [](const auto& left, const auto& right) {
    if (left.create_time != right.create_time) {
      return left.create_time < right.create_time;
    }
    return left.local_id < right.local_id;
  });
  *stamp_ = scanned_stamp;
  return messages;
}

live_message_source::stamp live_message_source::current_stamp() const {
  return {
    .database = stamp_file(message_database_),
    .wal = stamp_file(ksana::core::database_sidecar_path(message_database_, "-wal")),
  };
}

void live_message_source::refresh_snapshot() const {
  std::filesystem::create_directories(snapshot_database_.parent_path());
  std::error_code ignored;
  std::filesystem::remove(snapshot_database_, ignored);
  std::filesystem::remove(
    ksana::core::database_sidecar_path(snapshot_database_, "-wal"), ignored);
  std::filesystem::remove(
    ksana::core::database_sidecar_path(snapshot_database_, "-shm"), ignored);
  ksana::core::create_database_snapshots({{
    .source_path = message_database_,
    .snapshot_path = snapshot_database_,
  }});
}

} // namespace ksana::bridge
