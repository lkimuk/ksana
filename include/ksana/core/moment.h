#ifndef KSANA_CORE_MOMENT_H
#define KSANA_CORE_MOMENT_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ksana::core {

struct moment_live_photo {
  std::string video_url;
  std::string md5;
  std::string file_id;
  std::int64_t size = 0;
  std::string hd_md5;
  std::string hd_file_id;
  std::int64_t hd_size = 0;
  int duration = 0;
  int still_image_time_ms = 0;
};

struct moment_media {
  std::string url;
  std::string thumb;
  std::string md5;
  std::string token;
  std::string key;
  std::string enc_idx;
  int type = 0;
  int width = 0;
  int height = 0;
  std::int64_t size = 0;
  std::optional<moment_live_photo> live;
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

struct moment_export_options {
  std::filesystem::path sns_db_path;
  std::optional<std::size_t> limit = 50;
  std::optional<std::string> username;
};

enum class moment_media_download_kind {
  media,
  thumbnail,
  live_video,
};

enum class moment_media_download_status {
  downloaded,
  skipped_existing,
  failed,
};

struct moment_media_download_options {
  std::filesystem::path output_dir;
  bool include_thumbnails = false;
  bool include_live_videos = false;
  bool overwrite_existing = false;
  bool allow_insecure_http_fallback = true;
};

struct moment_media_download_result {
  std::size_t media_index = 0;
  moment_media_download_kind kind = moment_media_download_kind::media;
  moment_media_download_status status = moment_media_download_status::failed;
  std::string url;
  std::filesystem::path path;
  std::uintmax_t byte_size = 0;
  std::string error;
};

using moment_post_handler = std::function<void(moment_post)>;

std::string decode_xml_text(std::string_view text);
std::string normalize_sns_media_url(
  std::string_view url, std::string_view token = {}, bool is_video = false);
moment_post parse_moment_row(const moment_row& row);
moment_post parse_moment_xml(std::string_view raw_xml);
void export_moments(const moment_export_options& options, const moment_post_handler& handler);
std::vector<moment_post> export_moments(const moment_export_options& options);
std::vector<moment_media_download_result> download_moment_media(
  const moment_post& post, const moment_media_download_options& options);

} // namespace ksana::core

#endif // KSANA_CORE_MOMENT_H
