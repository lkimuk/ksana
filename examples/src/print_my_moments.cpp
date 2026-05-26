#include <ksana/ksana.h>

#include "example_support.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <format>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

std::set<std::string> load_columns(const std::filesystem::path& db_path, std::string_view table) {
  const ksana::examples::sqlite_database sqlite(db_path);
  std::set<std::string> columns;
  for (const auto& parts : sqlite.rows(std::format("pragma table_info(\"{}\");", table))) {
    if (parts.size() >= 2) {
      columns.insert(parts[1]);
    }
  }
  return columns;
}

std::optional<std::string> first_column(
  const std::set<std::string>& columns, std::initializer_list<std::string_view> candidates) {
  for (const auto candidate : candidates) {
    if (columns.find(std::string(candidate)) != columns.end()) {
      return std::string(candidate);
    }
  }
  return std::nullopt;
}

std::string quote_identifier(std::string_view name) {
  std::string output = "\"";
  for (const char value : name) {
    output += value == '"' ? "\"\"" : std::string(1, value);
  }
  output += '"';
  return output;
}

std::string sql_literal(std::string_view value) {
  std::string output = "'";
  for (const char ch : value) {
    if (ch == '\'') {
      output += "''";
    } else {
      output.push_back(ch);
    }
  }
  output += "'";
  return output;
}

std::string text_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", '')" : "null";
}

std::string hex_expr(const std::optional<std::string>& column) {
  return column ? "hex(coalesce(" + quote_identifier(*column) + ", ''))" : "''";
}

std::string int_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", 0)" : "0";
}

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

std::vector<ksana::core::moment_post> load_moments(
  const std::filesystem::path& db_path, int limit, std::string_view username_filter = {}) {
  constexpr std::string_view table = "SnsTimeLine";
  const auto columns = load_columns(db_path, table);
  if (columns.empty()) {
    throw std::runtime_error("SnsTimeLine table not found");
  }

  const auto id_col = first_column(columns, {"snsId", "SnsId", "sns_id", "id", "Id", "tid"});
  const auto tid_col = first_column(columns, {"tid", "Tid", "snsId", "SnsId", "sns_id", "id"});
  const auto username_col =
    first_column(columns, {"userName", "username", "UserName", "strUserName", "user_name"});
  const auto nickname_col =
    first_column(columns, {"nickName", "nickname", "NickName", "displayName"});
  const auto create_col =
    first_column(columns, {"createTime", "CreateTime", "createtime", "create_time", "timestamp"});
  const auto type_col = first_column(columns, {"type", "Type", "contentType", "ContentType"});
  const auto content_col =
    first_column(columns, {"contentDesc", "ContentDesc", "content_desc", "description", "desc"});
  const auto raw_col = first_column(
    columns, {"rawXml", "RawXml", "xml", "XML", "objectDesc", "ObjectDesc", "content", "Content",
               "pack_info_buf", "PackInfoBuf", "attrBuf", "AttrBuf", "buffer", "Buffer"});

  const auto order_expr = create_col ? quote_identifier(*create_col) + " desc" : "rowid desc";
  const auto where_expr =
    !username_filter.empty() && username_col
      ? std::format(" where {} = {}", quote_identifier(*username_col), sql_literal(username_filter))
      : std::string {};
  const auto query_limit = !username_filter.empty() && username_col ? limit : limit * 10;
  const auto sql =
    std::format("select {}, {}, {}, {}, {}, {}, {}, {} from {}{} order by {} limit {};",
      text_expr(id_col),
      text_expr(tid_col),
      text_expr(username_col),
      text_expr(nickname_col),
      int_expr(create_col),
      int_expr(type_col),
      hex_expr(content_col),
      hex_expr(raw_col),
      quote_identifier(table),
      where_expr,
      order_expr,
      query_limit);

  const ksana::examples::sqlite_database sqlite(db_path);
  std::vector<ksana::core::moment_post> posts;
  for (const auto& parts : sqlite.rows(sql)) {
    if (parts.size() < 8) {
      continue;
    }

    ksana::core::moment_row row{};
    row.id = parts[0];
    row.tid = parts[1];
    row.username = parts[2];
    row.nickname = parts[3];
    row.create_time = ksana::examples::number_parser::or_value<std::int64_t>(parts[4], 0);
    row.type = ksana::examples::number_parser::or_value<int>(parts[5], 0);
    row.content_desc = ksana::examples::hex_codec::text(parts[6]);
    row.raw_xml = ksana::examples::hex_codec::text(parts[7]);
    auto post = ksana::core::parse_moment_row(row);
    if (!username_filter.empty() && post.username != username_filter) {
      continue;
    }
    posts.push_back(std::move(post));
  }

  std::stable_sort(posts.begin(), posts.end(), [](const auto& left, const auto& right) {
    return left.create_time > right.create_time;
  });
  if (static_cast<int>(posts.size()) > limit) {
    posts.resize(static_cast<std::size_t>(limit));
  }
  return posts;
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

void write_post_text(std::ostream& output, std::size_t index, const ksana::core::moment_post& post) {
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
    const auto posts = load_moments(database.sqlite_path, 20, database.self_username);

    for (std::size_t index = 0; index < posts.size(); ++index) {
      write_post_text(std::cout, index, posts[index]);
    }
    return posts.empty() ? 1 : 0;
  } catch (const std::exception& error) {
    std::cerr << "print_moments failed: " << error.what() << '\n';
    return 1;
  }
}
