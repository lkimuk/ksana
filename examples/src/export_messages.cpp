#include <ksana/ksana.h>

#include "example_support.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

std::string json_escape(std::string_view text) {
  std::string output;
  output.reserve(text.size() + 8);
  for (const unsigned char value : text) {
    switch (value) {
    case '\\':
      output += "\\\\";
      break;
    case '"':
      output += "\\\"";
      break;
    case '\b':
      output += "\\b";
      break;
    case '\f':
      output += "\\f";
      break;
    case '\n':
      output += "\\n";
      break;
    case '\r':
      output += "\\r";
      break;
    case '\t':
      output += "\\t";
      break;
    default:
      if (value < 0x20) {
        constexpr char digits[] = "0123456789abcdef";
        output += "\\u00";
        output.push_back(digits[value >> 4]);
        output.push_back(digits[value & 0xf]);
      }
      else {
        output.push_back(static_cast<char>(value));
      }
      break;
    }
  }
  return output;
}

void write_json_string(std::ostream& output, std::string_view key, std::string_view value) {
  output << '"' << key << "\":\"" << json_escape(value) << '"';
}

void write_json_number(std::ostream& output, std::string_view key, std::int64_t value) {
  output << '"' << key << "\":" << value;
}

void write_json_bool(std::ostream& output, std::string_view key, bool value) {
  output << '"' << key << "\":" << (value ? "true" : "false");
}

void write_json_double(std::ostream& output, std::string_view key, double value) {
  output << '"' << key << "\":" << value;
}

void write_profile_json(std::ostream& output, const ksana::core::chat_contact_profile& profile) {
  output << '{';
  write_json_number(output, "id", profile.id);
  output << ',';
  write_json_string(output, "username", profile.username);
  output << ',';
  write_json_string(output, "display_name", profile.display_name);
  output << ',';
  write_json_string(output, "nickname", profile.nickname);
  output << ',';
  write_json_string(output, "remark", profile.remark);
  output << ',';
  write_json_string(output, "alias", profile.alias);
  output << ',';
  write_json_string(output, "province", profile.province);
  output << ',';
  write_json_string(output, "city", profile.city);
  output << ',';
  write_json_string(output, "big_head_url", profile.big_head_url);
  output << ',';
  write_json_string(output, "small_head_url", profile.small_head_url);
  output << '}';
}

void write_room_json(std::ostream& output, const ksana::core::chat_room_profile& room) {
  output << '{';
  write_json_string(output, "username", room.username);
  output << ',';
  write_json_string(output, "display_name", room.display_name);
  output << ',';
  write_json_string(output, "owner", room.owner);
  output << ',';
  write_json_number(output, "member_count", static_cast<std::int64_t>(room.member_count));
  output << '}';
}

void write_room_member_json(
  std::ostream& output, const ksana::core::chat_room_member_profile& member) {
  output << '{';
  write_json_string(output, "username", member.username);
  output << ',';
  write_json_string(output, "room_display_name", member.room_display_name);
  output << '}';
}

void write_avatar_json(std::ostream& output, const ksana::core::chat_avatar_profile& avatar) {
  output << '{';
  write_json_string(output, "username", avatar.username);
  output << ',';
  write_json_string(output, "md5", avatar.md5);
  output << ',';
  write_json_string(output, "path", avatar.path.string());
  output << ',';
  write_json_number(output, "update_time", avatar.update_time);
  output << ',';
  write_json_number(output, "byte_size", static_cast<std::int64_t>(avatar.byte_size));
  output << '}';
}

void write_image_json(std::ostream& output, const ksana::core::chat_message_image& image) {
  output << '{';
  write_json_string(output, "aes_key", image.aes_key);
  output << ',';
  write_json_string(output, "thumb_aes_key", image.thumb_aes_key);
  output << ',';
  write_json_string(output, "thumb_url", image.thumb_url);
  output << ',';
  write_json_string(output, "mid_url", image.mid_url);
  output << ',';
  write_json_string(output, "md5", image.md5);
  output << ',';
  write_json_string(output, "origin_source_md5", image.origin_source_md5);
  output << ',';
  write_json_number(output, "length", image.length);
  output << ',';
  write_json_number(output, "thumb_width", image.thumb_width);
  output << ',';
  write_json_number(output, "thumb_height", image.thumb_height);
  output << '}';
}

void write_video_json(std::ostream& output, const ksana::core::chat_message_video& video) {
  output << '{';
  write_json_string(output, "aes_key", video.aes_key);
  output << ',';
  write_json_string(output, "video_url", video.video_url);
  output << ',';
  write_json_string(output, "thumb_aes_key", video.thumb_aes_key);
  output << ',';
  write_json_string(output, "thumb_url", video.thumb_url);
  output << ',';
  write_json_string(output, "md5", video.md5);
  output << ',';
  write_json_string(output, "new_md5", video.new_md5);
  output << ',';
  write_json_string(output, "raw_md5", video.raw_md5);
  output << ',';
  write_json_number(output, "length", video.length);
  output << ',';
  write_json_number(output, "raw_length", video.raw_length);
  output << ',';
  write_json_number(output, "play_length", video.play_length);
  output << ',';
  write_json_number(output, "thumb_width", video.thumb_width);
  output << ',';
  write_json_number(output, "thumb_height", video.thumb_height);
  output << '}';
}

void write_app_json(std::ostream& output, const ksana::core::chat_message_app& app) {
  output << '{';
  write_json_string(output, "kind", ksana::core::chat_message_app_kind_name(app.kind));
  output << ',';
  write_json_number(output, "type", app.type);
  output << ',';
  write_json_number(output, "sdk_version", app.sdk_version);
  output << ',';
  write_json_string(output, "title", app.title);
  output << ',';
  write_json_string(output, "description", app.description);
  output << ',';
  write_json_string(output, "action", app.action);
  output << ',';
  write_json_string(output, "url", app.url);
  output << ',';
  write_json_string(output, "low_url", app.low_url);
  output << ',';
  write_json_string(output, "data_url", app.data_url);
  output << ',';
  write_json_string(output, "low_data_url", app.low_data_url);
  output << ',';
  write_json_string(output, "source_username", app.source_username);
  output << ',';
  write_json_string(output, "source_display_name", app.source_display_name);
  output << ',';
  write_json_string(output, "app_name", app.app_name);
  output << ',';
  write_json_string(output, "app_id", app.app_id);
  output << ',';
  write_json_string(output, "message_action", app.message_action);
  output << ',';
  write_json_string(output, "media_tag_name", app.media_tag_name);
  output << ',';
  write_json_string(output, "thumb_url", app.thumb_url);
  output << ',';
  write_json_string(output, "thumb_md5", app.thumb_md5);
  output << ',';
  write_json_string(output, "thumb_aes_key", app.thumb_aes_key);
  output << ',';
  write_json_string(output, "file_extension", app.file_extension);
  output << ',';
  write_json_string(output, "file_md5", app.file_md5);
  output << ',';
  write_json_string(output, "file_name", app.file_name);
  output << ',';
  write_json_string(output, "file_uploading_url", app.file_uploading_url);
  output << ',';
  write_json_string(output, "file_aes_key", app.file_aes_key);
  output << ',';
  write_json_number(output, "file_size", app.file_size);
  output << ',';
  write_json_string(output, "webview_share_url_original", app.webview_share_url_original);
  output << ',';
  write_json_string(output, "webview_share_url_open", app.webview_share_url_open);
  output << ',';
  write_json_string(output, "mini_program_username", app.mini_program_username);
  output << ',';
  write_json_string(output, "mini_program_app_id", app.mini_program_app_id);
  output << ',';
  write_json_string(output, "mini_program_page_path", app.mini_program_page_path);
  output << ',';
  write_json_number(output, "mini_program_service_type", app.mini_program_service_type);
  output << ',';
  write_json_string(output, "pat_from_username", app.pat_from_username);
  output << ',';
  write_json_string(output, "pat_chat_username", app.pat_chat_username);
  output << ',';
  write_json_string(output, "pat_patted_username", app.pat_patted_username);
  output << ',';
  write_json_string(output, "pat_suffix", app.pat_suffix);
  output << ',';
  write_json_string(output, "pat_template", app.pat_template);
  output << '}';
}

void write_location_json(std::ostream& output, const ksana::core::chat_message_location& location) {
  output << '{';
  if (location.latitude) {
    write_json_double(output, "latitude", *location.latitude);
  }
  else {
    output << "\"latitude\":null";
  }
  output << ',';
  if (location.longitude) {
    write_json_double(output, "longitude", *location.longitude);
  }
  else {
    output << "\"longitude\":null";
  }
  output << ',';
  write_json_number(output, "scale", location.scale);
  output << ',';
  write_json_string(output, "label", location.label);
  output << ',';
  write_json_string(output, "poi_name", location.poi_name);
  output << ',';
  write_json_string(output, "poi_id", location.poi_id);
  output << ',';
  write_json_string(output, "city_name", location.city_name);
  output << ',';
  write_json_string(output, "from_label", location.from_label);
  output << ',';
  write_json_string(output, "map_type", location.map_type);
  output << '}';
}

void write_contact_json(std::ostream& output, const ksana::core::chat_message_contact& contact) {
  output << '{';
  write_json_string(output, "username", contact.username);
  output << ',';
  write_json_string(output, "nickname", contact.nickname);
  output << ',';
  write_json_string(output, "alias", contact.alias);
  output << ',';
  write_json_string(output, "province", contact.province);
  output << ',';
  write_json_string(output, "city", contact.city);
  output << ',';
  write_json_string(output, "signature", contact.signature);
  output << ',';
  write_json_string(output, "big_head_url", contact.big_head_url);
  output << ',';
  write_json_string(output, "small_head_url", contact.small_head_url);
  output << ',';
  write_json_string(output, "brand_icon_url", contact.brand_icon_url);
  output << ',';
  write_json_string(output, "cert_info", contact.cert_info);
  output << ',';
  write_json_string(output, "antispam_ticket", contact.antispam_ticket);
  output << ',';
  write_json_string(output, "encrypt_username", contact.encrypt_username);
  output << ',';
  write_json_string(output, "openim_appid", contact.openim_appid);
  output << ',';
  write_json_number(output, "sex", contact.sex);
  output << '}';
}

void write_reference_json(
  std::ostream& output, const ksana::core::chat_message_reference& reference) {
  output << '{';
  write_json_string(output, "source_display_name", reference.source_display_name);
  output << ',';
  write_json_string(output, "source_username", reference.source_username);
  output << ',';
  write_json_string(output, "source_content", reference.source_content);
  output << ',';
  write_json_string(output, "source_create_time", reference.source_create_time);
  output << ',';
  write_json_string(output, "source_server_id", reference.source_server_id);
  output << ',';
  write_json_number(output, "source_type", reference.source_type);
  output << '}';
}

void write_system_json(std::ostream& output, const ksana::core::chat_message_system& system) {
  output << '{';
  write_json_string(output, "type", system.type);
  output << ',';
  write_json_string(output, "title", system.title);
  output << ',';
  write_json_string(output, "description", system.description);
  output << ',';
  write_json_string(output, "revoke_session", system.revoke_session);
  output << ',';
  write_json_string(output, "revoke_message_id", system.revoke_message_id);
  output << ',';
  write_json_string(output, "revoke_replace_message", system.revoke_replace_message);
  output << '}';
}

void write_message_json(std::ostream& output, const ksana::core::exported_chat_message& exported) {
  const auto& message = exported.message;
  const auto& enrichment = exported.enrichment;

  output << '{';
  write_json_string(output, "database", message.source_database);
  output << ',';
  write_json_string(output, "table", message.source_table);
  output << ',';
  write_json_number(output, "local_id", message.local_id);
  output << ',';
  write_json_number(output, "server_id", message.server_id);
  output << ',';
  write_json_string(output, "conversation", message.conversation);
  output << ',';
  write_json_number(output, "conversation_id", message.conversation_id);
  if (enrichment.conversation_contact) {
    output << ',';
    write_json_string(
      output, "conversation_display_name", enrichment.conversation_contact->display_name);
  }
  if (enrichment.room) {
    output << ",\"room\":";
    write_room_json(output, *enrichment.room);
  }
  if (enrichment.conversation_avatar) {
    output << ",\"conversation_local_avatar\":";
    write_avatar_json(output, *enrichment.conversation_avatar);
  }
  output << ',';
  write_json_string(output, "sender", message.sender);
  output << ',';
  write_json_number(output, "sender_id", message.sender_id);
  if (enrichment.sender) {
    output << ',';
    write_json_string(output, "sender_display_name", enrichment.sender->display_name);
    output << ',';
    write_json_string(output, "sender_remark", enrichment.sender->remark);
    output << ',';
    write_json_string(output, "sender_nickname", enrichment.sender->nickname);
    output << ',';
    write_json_string(output,
      "sender_avatar",
      enrichment.sender->small_head_url.empty() ? enrichment.sender->big_head_url
                                                : enrichment.sender->small_head_url);
    output << ",\"sender_profile\":";
    write_profile_json(output, *enrichment.sender);
  }
  if (enrichment.sender_avatar) {
    output << ',';
    write_json_string(output, "sender_local_avatar_path", enrichment.sender_avatar->path.string());
    output << ',';
    write_json_string(output, "sender_local_avatar_md5", enrichment.sender_avatar->md5);
    output << ",\"sender_local_avatar\":";
    write_avatar_json(output, *enrichment.sender_avatar);
  }
  if (enrichment.room_member) {
    if (!enrichment.room_member->room_display_name.empty()) {
      output << ',';
      write_json_string(
        output, "sender_room_display_name", enrichment.room_member->room_display_name);
    }
    output << ",\"sender_room_member\":";
    write_room_member_json(output, *enrichment.room_member);
  }
  if (enrichment.sender_is_room_member) {
    output << ',';
    write_json_bool(output, "sender_is_room_member", *enrichment.sender_is_room_member);
  }
  output << ',';
  write_json_bool(output, "is_outgoing", message.is_outgoing);
  output << ',';
  write_json_bool(output, "is_group", message.is_group);
  output << ',';
  write_json_number(output, "create_time", message.create_time);
  output << ',';
  write_json_number(output, "local_type", message.local_type);
  output << ',';
  write_json_number(output, "subtype", message.subtype);
  output << ',';
  write_json_string(output, "kind", ksana::core::chat_message_kind_name(message.kind));
  output << ',';
  write_json_string(output, "content", message.content);
  output << ',';
  write_json_string(output, "raw_content_hex", message.raw_content_hex);
  output << ',';
  write_json_string(output, "bytes_extra_hex", message.bytes_extra_hex);
  if (message.image) {
    output << ",\"image\":";
    write_image_json(output, *message.image);
  }
  if (message.video) {
    output << ",\"video\":";
    write_video_json(output, *message.video);
  }
  if (message.app) {
    output << ",\"app\":";
    write_app_json(output, *message.app);
  }
  if (message.location) {
    output << ",\"location\":";
    write_location_json(output, *message.location);
  }
  if (message.contact) {
    output << ",\"contact\":";
    write_contact_json(output, *message.contact);
  }
  if (message.reference) {
    output << ",\"reference\":";
    write_reference_json(output, *message.reference);
  }
  if (message.system) {
    output << ",\"system\":";
    write_system_json(output, *message.system);
  }
  output << "}\n";
}

std::optional<ksana::core::message_export_options> parse_args(int argc, char** argv) {
  if (argc < 2) {
    return std::nullopt;
  }

  ksana::core::message_export_options options{};
  options.message_db_path = argv[1];
  for (int index = 2; index < argc; ++index) {
    const std::string_view arg = argv[index];
    if (arg == "--group-only") {
      options.group_only = true;
      continue;
    }
    if (arg == "--contacts") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.contacts_db_path = argv[++index];
      continue;
    }
    if (arg == "--head-images") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.head_images_db_path = argv[++index];
      continue;
    }
    if (arg == "--avatar-output") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.avatar_output_dir = argv[++index];
      continue;
    }
    if (arg == "--self") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.self_username = argv[++index];
      continue;
    }

    options.limit_per_table = ksana::examples::number_parser::or_value<int>(arg, 100);
    if (options.limit_per_table <= 0) {
      options.limit_per_table = 100;
    }
  }
  return options;
}

} // namespace

int main(int argc, char** argv) {
  const auto options = parse_args(argc, argv);
  if (!options) {
    std::cerr << "usage: export_messages <message.sqlite> [limit-per-table] [--group-only] "
                 "[--contacts <contact.sqlite>] [--head-images <head_image.sqlite>] "
                 "[--avatar-output <dir>] [--self <username>]\n";
    return 2;
  }

  try {
    std::size_t exported = 0;
    ksana::core::export_chat_messages(*options, [&](ksana::core::exported_chat_message message) {
      write_message_json(std::cout, message);
      ++exported;
    });

    if (exported == 0) {
      std::cerr << "no messages exported; check schema or try without --group-only\n";
      return 1;
    }
  }
  catch (const std::exception& error) {
    std::cerr << "export_messages failed: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
