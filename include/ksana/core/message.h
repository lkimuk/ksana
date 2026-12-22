#ifndef KSANA_CORE_MESSAGE_H
#define KSANA_CORE_MESSAGE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace ksana::core {

enum class chat_message_kind {
  unknown,
  text,
  image,
  voice,
  video,
  emoticon,
  app,
  file,
  location,
  contact,
  system,
};

enum class chat_message_app_kind {
  unknown,
  link,
  file,
  sticker,
  record,
  note,
  mini_program,
  reference,
  pat,
};

struct chat_message_row {
  std::string source_database;
  std::string source_table;
  std::int64_t local_id = 0;
  std::int64_t server_id = 0;
  std::int64_t conversation_id = 0;
  std::int64_t sender_id = 0;
  bool is_outgoing = false;
  std::int64_t create_time = 0;
  int local_type = 0;
  int subtype = 0;
  std::string conversation;
  std::string sender;
  std::string content;
  std::string raw_content_hex;
  std::string bytes_extra_hex;
};

struct chat_message_image {
  std::string aes_key;
  std::string thumb_aes_key;
  std::string thumb_url;
  std::string mid_url;
  std::string md5;
  std::string origin_source_md5;
  std::int64_t length = 0;
  int thumb_width = 0;
  int thumb_height = 0;
};

struct chat_message_video {
  std::string aes_key;
  std::string video_url;
  std::string thumb_aes_key;
  std::string thumb_url;
  std::string md5;
  std::string new_md5;
  std::string raw_md5;
  std::int64_t length = 0;
  std::int64_t raw_length = 0;
  int play_length = 0;
  int thumb_width = 0;
  int thumb_height = 0;
};

struct chat_message_app {
  chat_message_app_kind kind = chat_message_app_kind::unknown;
  int type = 0;
  int sdk_version = 0;
  std::string title;
  std::string description;
  std::string action;
  std::string url;
  std::string low_url;
  std::string data_url;
  std::string low_data_url;
  std::string source_username;
  std::string source_display_name;
  std::string app_name;
  std::string app_id;
  std::string message_action;
  std::string media_tag_name;
  std::string thumb_url;
  std::string thumb_md5;
  std::string thumb_aes_key;
  std::string file_extension;
  std::string file_md5;
  std::string file_name;
  std::string file_uploading_url;
  std::string file_aes_key;
  std::int64_t file_size = 0;
  std::string webview_share_url_original;
  std::string webview_share_url_open;
  std::string mini_program_username;
  std::string mini_program_app_id;
  std::string mini_program_page_path;
  int mini_program_service_type = 0;
  std::string pat_from_username;
  std::string pat_chat_username;
  std::string pat_patted_username;
  std::string pat_suffix;
  std::string pat_template;
};

struct chat_message_location {
  std::optional<double> latitude;
  std::optional<double> longitude;
  int scale = 0;
  std::string label;
  std::string poi_name;
  std::string poi_id;
  std::string city_name;
  std::string from_label;
  std::string map_type;
};

struct chat_message_contact {
  std::string username;
  std::string nickname;
  std::string alias;
  std::string province;
  std::string city;
  std::string signature;
  std::string big_head_url;
  std::string small_head_url;
  std::string brand_icon_url;
  std::string cert_info;
  std::string antispam_ticket;
  std::string encrypt_username;
  std::string openim_appid;
  int sex = 0;
};

struct chat_message_reference {
  std::string source_display_name;
  std::string source_username;
  std::string source_content;
  std::string source_create_time;
  std::string source_server_id;
  int source_type = 0;
};

struct chat_message_system {
  std::string type;
  std::string title;
  std::string description;
  std::string revoke_session;
  std::string revoke_message_id;
  std::string revoke_replace_message;
};

struct chat_message {
  std::string source_database;
  std::string source_table;
  std::int64_t local_id = 0;
  std::int64_t server_id = 0;
  std::int64_t conversation_id = 0;
  std::int64_t sender_id = 0;
  bool is_outgoing = false;
  bool is_group = false;
  std::int64_t create_time = 0;
  int local_type = 0;
  int subtype = 0;
  chat_message_kind kind = chat_message_kind::unknown;
  std::string conversation;
  std::string sender;
  std::string content;
  std::string raw_content_hex;
  std::string bytes_extra_hex;
  std::optional<chat_message_image> image;
  std::optional<chat_message_video> video;
  std::optional<chat_message_app> app;
  std::optional<chat_message_location> location;
  std::optional<chat_message_contact> contact;
  std::optional<chat_message_reference> reference;
  std::optional<chat_message_system> system;
  // History reads retain the indexed precision and distinguish missing direction from incoming.
  std::int64_t create_time_ms = 0;
  bool direction_known = false;
};

bool is_chat_room_username(std::string_view username);
bool is_zstd_message_content(std::span<const std::byte> content);
std::optional<std::string> decompress_zstd_message_content(
  std::span<const std::byte> content, std::size_t max_output_size = 16 * 1024 * 1024);
chat_message_kind classify_chat_message(int local_type, int subtype, std::string_view content);
std::string_view chat_message_kind_name(chat_message_kind kind);
std::string_view chat_message_app_kind_name(chat_message_app_kind kind);
chat_message normalize_chat_message(const chat_message_row& row);

} // namespace ksana::core

#endif // KSANA_CORE_MESSAGE_H
