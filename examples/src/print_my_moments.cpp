#include <ksana/ksana.h>

#include "example_support.h"

#include <cstddef>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

std::string json_escape(std::string_view text) {
  std::string output;
  for (const unsigned char value : text) {
    switch (value) {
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
      output.push_back(static_cast<char>(value));
      break;
    }
  }
  return output;
}

void write_json_string(std::ostream& output, std::string_view key, std::string_view value) {
  output << '"' << key << "\":\"" << json_escape(value) << '"';
}

void write_post_json(std::ostream& output, const ksana::core::moment_post& post) {
  output << "{";
  write_json_string(output, "id", post.id);
  output << ',';
  write_json_string(output, "username", post.username);
  output << ',';
  write_json_string(output, "nickname", post.nickname);
  output << ",\"createTime\":" << post.create_time << ",\"type\":" << post.type << ',';
  write_json_string(output, "contentDesc", post.content_desc);
  output << ",\"mediaCount\":" << post.media.size() << ",\"commentCount\":" << post.comments.size();
  output << "}";
}

std::string format_timestamp(std::int64_t timestamp) {
  if (timestamp <= 0) {
    return "unknown";
  }

  std::time_t value = static_cast<std::time_t>(timestamp);
  std::tm local_time{};
#ifdef _WIN32
  if (localtime_s(&local_time, &value) != 0) {
    return "unknown";
  }
#else
  if (localtime_r(&value, &local_time) == nullptr) {
    return "unknown";
  }
#endif

  char buffer[32]{};
  if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time) == 0) {
    return "unknown";
  }
  return buffer;
}

std::string display_name(const ksana::core::moment_post& post) {
  if (!post.nickname.empty()) {
    return post.nickname;
  }
  if (!post.username.empty()) {
    return post.username;
  }
  return "(unknown)";
}

void write_post_text(
  std::ostream& output, std::size_t index, const ksana::core::moment_post& post) {
  output << "----- #" << (index + 1) << " -----\n";
  output << "nickname: " << display_name(post) << '\n';
  output << "time: " << format_timestamp(post.create_time) << '\n';
  output << "content: " << (post.content_desc.empty() ? "(empty)" : post.content_desc) << "\n\n";
}

std::string clean_account_id(std::string account_id) {
  if (account_id.rfind("wxid_", 0) != 0) {
    return account_id;
  }

  const auto last_underscore = account_id.rfind('_');
  if (last_underscore != std::string::npos && last_underscore > 5) {
    return account_id.substr(0, last_underscore);
  }
  return account_id;
}

struct decrypted_sns_database {
  std::filesystem::path sqlite_path;
  std::string self_username;
};

decrypted_sns_database decrypt_first_available_sns_db() {
  const auto db_paths = ksana::core::discover_sns_databases();
  if (db_paths.empty()) {
    throw std::runtime_error("no sns.db found under default xwechat_files root");
  }

  const auto candidates = ksana::core::find_keys_for_databases(db_paths);
  if (candidates.empty()) {
    throw std::runtime_error("no verified key candidates for discovered sns.db files");
  }

  const auto output_dir = std::filesystem::current_path() / "build" / "moment_output";
  std::filesystem::create_directories(output_dir);

  for (const auto& db_path : db_paths) {
    for (const auto& candidate : candidates) {
      if (!ksana::core::validate_key(db_path, candidate)) {
        continue;
      }

      const auto account = db_path.parent_path().parent_path().parent_path().filename().string();
      const auto output_path = output_dir / (account + "_sns.db.sqlite");
      ksana::core::decrypt_database(db_path, output_path, candidate);
      return {output_path, clean_account_id(account)};
    }
  }

  throw std::runtime_error("failed to decrypt any discovered sns.db");
}

} // namespace

int main() {
#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
#endif

  try {
    const auto database = decrypt_first_available_sns_db();
    ksana::core::moment_export_options options;
    options.sns_db_path = database.sqlite_path;
    options.limit = 20;
    options.username = database.self_username;
    const auto posts = ksana::core::export_moments(options);

    for (std::size_t index = 0; index < posts.size(); ++index) {
      write_post_text(std::cout, index, posts[index]);
    }
    return posts.empty() ? 1 : 0;
  }
  catch (const std::exception& error) {
    std::cerr << "print_moments failed: " << error.what() << '\n';
    return 1;
  }
}
