#ifndef KSANA_CORE_MESSAGE_EXPORTER_H
#define KSANA_CORE_MESSAGE_EXPORTER_H

#include <ksana/core/message.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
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

struct message_export_options {
  std::filesystem::path message_db_path;
  std::filesystem::path contacts_db_path;
  std::filesystem::path head_images_db_path;
  std::filesystem::path avatar_output_dir;
  std::string self_username;
  int limit_per_table = 100;
  bool group_only = false;
};

using exported_chat_message_handler = std::function<void(exported_chat_message)>;

void export_chat_messages(
  const message_export_options& options, const exported_chat_message_handler& handler);

std::vector<exported_chat_message> export_chat_messages(const message_export_options& options);

} // namespace ksana::core

#endif // KSANA_CORE_MESSAGE_EXPORTER_H
