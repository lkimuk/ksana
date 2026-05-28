#include <ksana/ksana.h>

#include "example_support.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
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

void write_live_photo_json(std::ostream& output, const ksana::core::moment_live_photo& live) {
  output << '{';
  write_json_string(output, "videoUrl", live.video_url);
  output << ',';
  write_json_string(output, "md5", live.md5);
  output << ',';
  write_json_string(output, "fileId", live.file_id);
  output << ',';
  write_json_number(output, "size", live.size);
  output << ',';
  write_json_string(output, "hdMd5", live.hd_md5);
  output << ',';
  write_json_string(output, "hdFileId", live.hd_file_id);
  output << ',';
  write_json_number(output, "hdSize", live.hd_size);
  output << ',';
  write_json_number(output, "duration", live.duration);
  output << ',';
  write_json_number(output, "stillImageTimeMs", live.still_image_time_ms);
  output << '}';
}

void write_json_double(std::ostream& output, std::string_view key, double value) {
  output << '"' << key << "\":" << value;
}

void write_media_json(std::ostream& output, const ksana::core::moment_media& media) {
  output << '{';
  write_json_string(output, "url", media.url);
  output << ',';
  write_json_string(output, "thumb", media.thumb);
  output << ',';
  write_json_string(output, "md5", media.md5);
  output << ',';
  write_json_string(output, "token", media.token);
  output << ',';
  write_json_string(output, "key", media.key);
  output << ',';
  write_json_string(output, "encIdx", media.enc_idx);
  output << ',';
  write_json_number(output, "type", media.type);
  output << ',';
  write_json_number(output, "width", media.width);
  output << ',';
  write_json_number(output, "height", media.height);
  output << ',';
  write_json_number(output, "size", media.size);
  output << ',';
  output << "\"live\":";
  if (media.live) {
    write_live_photo_json(output, *media.live);
  }
  else {
    output << "null";
  }
  output << '}';
}

void write_comment_emoji_json(
  std::ostream& output, const ksana::core::moment_comment_emoji& emoji) {
  output << '{';
  write_json_string(output, "url", emoji.url);
  output << ',';
  write_json_string(output, "md5", emoji.md5);
  output << ',';
  write_json_string(output, "encryptUrl", emoji.encrypt_url);
  output << ',';
  write_json_string(output, "aesKey", emoji.aes_key);
  output << ',';
  write_json_number(output, "width", emoji.width);
  output << ',';
  write_json_number(output, "height", emoji.height);
  output << '}';
}

void write_location_json(std::ostream& output, const ksana::core::moment_location& location) {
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
  write_json_string(output, "city", location.city);
  output << ',';
  write_json_string(output, "country", location.country);
  output << ',';
  write_json_string(output, "poiName", location.poi_name);
  output << ',';
  write_json_string(output, "poiAddress", location.poi_address);
  output << ',';
  write_json_string(output, "poiAddressName", location.poi_address_name);
  output << ',';
  write_json_string(output, "label", location.label);
  output << '}';
}

void write_post_json(std::ostream& output, const ksana::core::moment_post& post) {
  output << "{";
  write_json_string(output, "id", post.id);
  output << ',';
  write_json_string(output, "tid", post.tid);
  output << ',';
  write_json_string(output, "username", post.username);
  output << ',';
  write_json_string(output, "nickname", post.nickname);
  output << ",\"createTime\":" << post.create_time << ",\"type\":" << post.type << ',';
  write_json_string(output, "contentDesc", post.content_desc);
  output << ',';
  write_json_string(output, "linkTitle", post.link_title);
  output << ',';
  write_json_string(output, "linkUrl", post.link_url);
  output << ",\"media\":[";
  for (std::size_t index = 0; index < post.media.size(); ++index) {
    if (index != 0) {
      output << ',';
    }
    write_media_json(output, post.media[index]);
  }
  output << "],\"likes\":[";
  for (std::size_t index = 0; index < post.likes.size(); ++index) {
    if (index != 0) {
      output << ',';
    }
    output << '{';
    write_json_string(output, "username", post.likes[index].username);
    output << ',';
    write_json_string(output, "nickname", post.likes[index].nickname);
    output << '}';
  }
  output << "],\"comments\":[";
  for (std::size_t index = 0; index < post.comments.size(); ++index) {
    if (index != 0) {
      output << ',';
    }
    const auto& comment = post.comments[index];
    output << '{';
    write_json_string(output, "id", comment.id);
    output << ',';
    write_json_string(output, "username", comment.username);
    output << ',';
    write_json_string(output, "nickname", comment.nickname);
    output << ',';
    write_json_string(output, "content", comment.content);
    output << ',';
    write_json_string(output, "refCommentId", comment.ref_comment_id);
    output << ',';
    write_json_string(output, "refUsername", comment.ref_username);
    output << ',';
    write_json_string(output, "refNickname", comment.ref_nickname);
    output << ",\"emojis\":[";
    for (std::size_t emoji_index = 0; emoji_index < comment.emojis.size(); ++emoji_index) {
      if (emoji_index != 0) {
        output << ',';
      }
      write_comment_emoji_json(output, comment.emojis[emoji_index]);
    }
    output << ']';
    output << '}';
  }
  output << ']';
  if (post.location) {
    output << ",\"location\":";
    write_location_json(output, *post.location);
  }
  output << '}';
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: export_moments <sns.sqlite> [limit]\n";
    return 2;
  }

  int limit = 50;
  if (argc >= 3) {
    limit = std::max(1, ksana::examples::number_parser::or_value<int>(argv[2], 0));
  }

  try {
    ksana::core::moment_export_options options;
    options.sns_db_path = std::filesystem::path(argv[1]);
    options.limit = static_cast<std::size_t>(limit);
    const auto posts = ksana::core::export_moments(options);
    std::cout << "[\n";
    for (std::size_t index = 0; index < posts.size(); ++index) {
      std::cout << "  ";
      write_post_json(std::cout, posts[index]);
      std::cout << (index + 1 == posts.size() ? "\n" : ",\n");
    }
    std::cout << "]\n";
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << "export_moments failed: " << error.what() << '\n';
    return 1;
  }
}
