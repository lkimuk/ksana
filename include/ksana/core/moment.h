#ifndef KSANA_CORE_MOMENT_H
#define KSANA_CORE_MOMENT_H

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ksana::core {

struct moment_media {
  std::string url;
  std::string thumb;
  std::string md5;
  std::string token;
  std::string key;
  std::string enc_idx;
};

struct moment_comment_emoji {
  std::string url;
  std::string md5;
  std::string encrypt_url;
  std::string aes_key;
  int width = 0;
  int height = 0;
};

struct moment_comment {
  std::string id;
  std::string username;
  std::string nickname;
  std::string content;
  std::string ref_comment_id;
  std::string ref_username;
  std::string ref_nickname;
  std::vector<moment_comment_emoji> emojis;
};

struct moment_like {
  std::string username;
  std::string nickname;
};

struct moment_location {
  std::optional<double> latitude;
  std::optional<double> longitude;
  std::string city;
  std::string country;
  std::string poi_name;
  std::string poi_address;
  std::string poi_address_name;
  std::string label;
};

struct moment_post {
  std::string id;
  std::string tid;
  std::string username;
  std::string nickname;
  std::int64_t create_time = 0;
  int type = 0;
  std::string content_desc;
  std::string link_title;
  std::string link_url;
  std::vector<moment_media> media;
  std::vector<moment_like> likes;
  std::vector<moment_comment> comments;
  std::optional<moment_location> location;
  std::string raw_xml;
};

struct moment_row {
  std::string id;
  std::string tid;
  std::string username;
  std::string nickname;
  std::int64_t create_time = 0;
  int type = 0;
  std::string content_desc;
  std::string raw_xml;
};

std::string decode_xml_text(std::string_view text);
std::string normalize_sns_media_url(
  std::string_view url, std::string_view token = {}, bool is_video = false);
moment_post parse_moment_row(const moment_row& row);
moment_post parse_moment_xml(std::string_view raw_xml);

} // namespace ksana::core

#endif // KSANA_CORE_MOMENT_H
