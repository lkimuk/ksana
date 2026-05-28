#include <ksana/core/moment.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

std::string json_escape(std::string_view value) {
  std::string output;
  output.reserve(value.size() + 2);
  for (const char ch : value) {
    switch (ch) {
    case '\\':
      output += "\\\\";
      break;
    case '"':
      output += "\\\"";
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
      output.push_back(ch);
      break;
    }
  }
  return output;
}

std::string_view kind_name(ksana::core::moment_media_download_kind kind) {
  switch (kind) {
  case ksana::core::moment_media_download_kind::media:
    return "media";
  case ksana::core::moment_media_download_kind::thumbnail:
    return "thumbnail";
  case ksana::core::moment_media_download_kind::live_video:
    return "live_video";
  }
  return "unknown";
}

std::string_view status_name(ksana::core::moment_media_download_status status) {
  switch (status) {
  case ksana::core::moment_media_download_status::downloaded:
    return "downloaded";
  case ksana::core::moment_media_download_status::skipped_existing:
    return "skipped_existing";
  case ksana::core::moment_media_download_status::failed:
    return "failed";
  }
  return "unknown";
}

bool parse_flag(std::string_view value, std::string_view flag) { return value == flag; }

void print_usage() {
  std::cerr << "usage: download_moment_media <sns.sqlite> <output-dir> [limit] "
               "[--thumbs] [--live] [--overwrite] [--no-http-fallback]\n";
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    print_usage();
    return 1;
  }

  try {
    ksana::core::moment_export_options export_options;
    export_options.sns_db_path = argv[1];
    export_options.limit = 50;

    ksana::core::moment_media_download_options download_options;
    download_options.output_dir = argv[2];

    for (int index = 3; index < argc; ++index) {
      const std::string_view arg = argv[index];
      if (parse_flag(arg, "--thumbs")) {
        download_options.include_thumbnails = true;
      }
      else if (parse_flag(arg, "--live")) {
        download_options.include_live_videos = true;
      }
      else if (parse_flag(arg, "--overwrite")) {
        download_options.overwrite_existing = true;
      }
      else if (parse_flag(arg, "--no-http-fallback")) {
        download_options.allow_insecure_http_fallback = false;
      }
      else {
        export_options.limit = static_cast<std::size_t>(std::stoull(std::string(arg)));
      }
    }

    std::size_t posts_seen = 0;
    std::size_t results_seen = 0;
    std::size_t failures = 0;
    const auto posts = ksana::core::export_moments(export_options);
    for (const auto& post : posts) {
      ++posts_seen;
      const auto results = ksana::core::download_moment_media(post, download_options);
      for (const auto& result : results) {
        ++results_seen;
        if (result.status == ksana::core::moment_media_download_status::failed) {
          ++failures;
        }
        std::cout << "{\"post_id\":\"" << json_escape(post.id)
                  << "\",\"media_index\":" << result.media_index << ",\"kind\":\""
                  << kind_name(result.kind) << "\",\"status\":\"" << status_name(result.status)
                  << "\",\"url\":\"" << json_escape(result.url) << "\",\"path\":\""
                  << json_escape(result.path.string()) << "\",\"byte_size\":" << result.byte_size
                  << ",\"error\":\"" << json_escape(result.error) << "\"}\n";
      }
    }

    std::cout.flush();
    std::cerr << "posts: " << posts_seen << "\nresults: " << results_seen
              << "\nfailures: " << failures << '\n';
    return failures == 0 ? 0 : 2;
  }
  catch (const std::exception& error) {
    std::cerr << "download_moment_media failed: " << error.what() << '\n';
    return 1;
  }
}
