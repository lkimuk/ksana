#ifndef KSANA_CORE_MESSAGE_EXPORTER_H
#define KSANA_CORE_MESSAGE_EXPORTER_H

#include <ksana/core/message.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ksana::core {

struct chat_contact_profile {
  std::int64_t id = 0;
  std::string username;
  std::string display_name;
  std::string nickname;
  std::string remark;
  std::string alias;
  std::string province;
  std::string city;
  std::string big_head_url;
  std::string small_head_url;
};

struct chat_room_profile {
  std::string username;
  std::string display_name;
  std::string owner;
  std::size_t member_count = 0;
};

struct chat_room_member_profile {
  std::string username;
  std::string room_display_name;
};

struct chat_avatar_profile {
  std::string username;
  std::string md5;
  std::filesystem::path path;
  std::int64_t update_time = 0;
  std::size_t byte_size = 0;
};

struct chat_message_enrichment {
  std::optional<chat_contact_profile> conversation_contact;
  std::optional<chat_room_profile> room;
  std::optional<chat_avatar_profile> conversation_avatar;
  std::optional<chat_contact_profile> sender;
  std::optional<chat_room_member_profile> room_member;
  std::optional<chat_avatar_profile> sender_avatar;
  std::optional<bool> sender_is_room_member;
};

struct exported_chat_message {
  chat_message message;
  chat_message_enrichment enrichment;
};

struct chat_room_member {
  chat_room_profile room;
  chat_contact_profile contact;
  std::string room_display_name;
};

struct chat_room_member_city_stat {
  std::string province;
  std::string city;
  std::size_t member_count = 0;
};

struct message_export_options {
  std::filesystem::path message_db_path;
  std::filesystem::path contacts_db_path;
  std::filesystem::path head_images_db_path;
  std::filesystem::path avatar_output_dir;
  std::string self_username;
  int limit_per_table = 100;
  bool group_only = false;
};

struct chat_frequency_options {
  std::filesystem::path message_db_path;
  std::string conversation;
  std::int64_t from_time = 0;
  std::int64_t to_time = 0;
};

struct chat_daily_message_count {
  std::int64_t day = 0;
  std::size_t count = 0;
};

struct chat_conversation_summary {
  exported_chat_message latest;
  std::size_t count;
};

// Where a display name came from: nicknames are self-chosen and can be any
// word, remarks are deliberately set by the owner. Callers can weight evidence
// accordingly. Room display names are not visited here; they come from
// chat_room_member_export_options::room_display_name and room_members().
enum class chat_contact_name_source {
  nickname,
  remark,
};

// Snapshot of row locations, not message bodies. Paths must belong to one account.
class chat_history {
public:
  chat_history(const std::vector<std::filesystem::path>& paths, const message_export_options& options);
  [[nodiscard]] std::vector<chat_conversation_summary> conversations() const;
  // Account-wide counts need neither message bodies nor a second scan of every table.
  void visit_timeline(const std::string& conversation,
    const std::function<bool(std::int64_t time_ms, int local_type)>& visitor) const;
  [[nodiscard]] std::optional<chat_contact_profile> contact(const std::string& username) const;
  void visit_contact_names(
    const std::function<bool(const std::string&, chat_contact_name_source)>& visitor) const;
  [[nodiscard]] std::vector<chat_room_member> room_members(const std::string& conversation) const;
  [[nodiscard]] const std::string& self_username() const;
  // Skip the newest 'offset' messages and return the preceding page oldest first.
  [[nodiscard]] std::vector<exported_chat_message> page(
    const std::string& conversation, std::size_t offset, std::size_t limit) const;
  // Half-open millisecond range, with positions relative to the full conversation.
  // Read only metadata and app subtypes unless text is requested. Return false to stop.
  void visit_activity(const std::string& conversation, bool include_text,
    const std::function<bool(std::size_t, const chat_message&)>& visitor,
    std::int64_t from_ms = 0, std::optional<std::int64_t> until_ms = std::nullopt) const;
  // Results preserve request order, including repeated positions.
  [[nodiscard]] std::vector<exported_chat_message> messages_at(
    const std::string& conversation, const std::vector<std::size_t>& positions) const;
  [[nodiscard]] std::vector<chat_daily_message_count> daily_counts(
    const std::string& conversation, std::int64_t from_time, std::int64_t to_time) const;

private:
  struct index;
  std::shared_ptr<const index> index_;
};

struct chat_room_member_export_options {
  std::filesystem::path contacts_db_path;
  std::optional<std::string> room_username;
  std::optional<std::string> room_display_name;
};

struct chat_room_member_city_stat_options {
  chat_room_member_export_options members;
  bool include_unknown_location = true;
};

using exported_chat_message_handler = std::function<void(exported_chat_message)>;
using chat_room_member_handler = std::function<void(chat_room_member)>;

void export_chat_messages(
  const message_export_options& options, const exported_chat_message_handler& handler);

std::vector<exported_chat_message> export_chat_messages(const message_export_options& options);

std::vector<chat_daily_message_count> summarize_chat_message_daily_counts(
  const chat_frequency_options& options);

void export_chat_room_members(
  const chat_room_member_export_options& options, const chat_room_member_handler& handler);

std::vector<chat_room_member> export_chat_room_members(
  const chat_room_member_export_options& options);

std::vector<chat_room_member_city_stat> summarize_chat_room_member_cities(
  const chat_room_member_city_stat_options& options);

std::vector<chat_room_member_city_stat> summarize_chat_room_member_cities(
  const chat_room_member_export_options& options);

} // namespace ksana::core

#endif // KSANA_CORE_MESSAGE_EXPORTER_H
