#include <ksana/ksana.h>

#include <array>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace {

std::filesystem::path sqlite3_path() {
  const std::filesystem::path bundled{"D:\\softwares\\sqlite3\\sqlite3.exe"};
  if (std::filesystem::exists(bundled)) {
    return bundled;
  }
  return "sqlite3";
}

std::string trim_line(std::string line) {
  while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
    line.pop_back();
  }
  return line;
}

std::vector<std::string> split_tab(const std::string& line) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (start <= line.size()) {
    const auto end = line.find('\t', start);
    if (end == std::string::npos) {
      parts.push_back(line.substr(start));
      break;
    }
    parts.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}

std::string run_sqlite(const std::filesystem::path& db_path, const std::string& sql) {
  const auto sql_path = std::filesystem::temp_directory_path() / "ksana_export_moments.sql";
  {
    std::ofstream sql_file(sql_path, std::ios::binary | std::ios::trunc);
    sql_file << sql;
  }

  const auto command = "cmd /c \"\"" + sqlite3_path().string() + "\" -tabs -noheader \"" +
                       db_path.string() + "\" < \"" + sql_path.string() + "\"\"";
  FILE* pipe = popen(command.c_str(), "r");
  if (pipe == nullptr) {
    throw std::runtime_error("failed to run sqlite3");
  }

  std::string output;
  std::array<char, 8192> buffer{};
  while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
    output += buffer.data();
  }

  const auto exit_code = pclose(pipe);
  if (exit_code != 0) {
    throw std::runtime_error("sqlite3 command failed");
  }
  return output;
}

std::set<std::string> load_columns(const std::filesystem::path& db_path, std::string_view table) {
  const auto output = run_sqlite(db_path, "pragma table_info(\"" + std::string(table) + "\");");
  std::set<std::string> columns;
  std::istringstream stream(output);
  std::string line;
  while (std::getline(stream, line)) {
    const auto parts = split_tab(trim_line(line));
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
    if (value == '"') {
      output += "\"\"";
    } else {
      output.push_back(value);
    }
  }
  output += '"';
  return output;
}

std::string text_expr(const std::optional<std::string>& column) {
  if (!column) {
    return "null";
  }
  return "coalesce(" + quote_identifier(*column) + ", '')";
}

std::string hex_expr(const std::optional<std::string>& column) {
  if (!column) {
    return "''";
  }
  return "hex(coalesce(" + quote_identifier(*column) + ", ''))";
}

std::string int_expr(const std::optional<std::string>& column) {
  if (!column) {
    return "0";
  }
  return "coalesce(" + quote_identifier(*column) + ", 0)";
}

std::optional<unsigned char> parse_hex_byte(std::string_view text) {
  if (text.size() != 2) {
    return std::nullopt;
  }

  unsigned int value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value, 16);
  if (result.ec != std::errc{} || result.ptr != end || value > 0xff) {
    return std::nullopt;
  }
  return static_cast<unsigned char>(value);
}

std::string hex_to_text(std::string_view hex) {
  std::string output;
  output.reserve(hex.size() / 2);
  for (std::size_t index = 0; index + 1 < hex.size(); index += 2) {
    const auto byte = parse_hex_byte(hex.substr(index, 2));
    if (!byte || *byte == 0) {
      continue;
    }
    output.push_back(static_cast<char>(*byte));
  }
  return output;
}

std::int64_t parse_i64(std::string_view text) {
  std::int64_t value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value);
  return result.ec == std::errc{} ? value : 0;
}

int parse_int(std::string_view text) {
  int value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value);
  return result.ec == std::errc{} ? value : 0;
}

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
      } else {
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

std::vector<ksana::core::moment_post> load_moments(
  const std::filesystem::path& db_path, int limit) {
  constexpr std::string_view table = "SnsTimeLine";
  const auto columns = load_columns(db_path, table);
  if (columns.empty()) {
    throw std::runtime_error("SnsTimeLine table not found or has no visible columns");
  }

  const auto id_col = first_column(columns, {"snsId", "SnsId", "sns_id", "id", "Id"});
  const auto tid_col = first_column(columns, {"tid", "Tid", "snsId", "SnsId", "sns_id", "id"});
  const auto username_col =
    first_column(columns, {"userName", "username", "UserName", "strUserName", "user_name"});
  const auto nickname_col =
    first_column(columns, {"nickName", "nickname", "NickName", "displayName"});
  const auto create_col =
    first_column(columns, {"createTime", "CreateTime", "createtime", "create_time", "timestamp"});
  const auto type_col = first_column(columns, {"type", "Type", "contentType", "ContentType"});
  const auto content_col = first_column(
    columns, {"contentDesc", "ContentDesc", "content_desc", "description", "desc"});
  const auto raw_col = first_column(
    columns, {"rawXml", "RawXml", "xml", "XML", "objectDesc", "ObjectDesc", "content", "Content",
               "pack_info_buf", "PackInfoBuf", "attrBuf", "AttrBuf", "buffer", "Buffer"});

  const auto order_expr = create_col ? quote_identifier(*create_col) + " desc" : "rowid desc";
  std::ostringstream sql;
  sql << "select " << text_expr(id_col) << ", " << text_expr(tid_col) << ", "
      << text_expr(username_col) << ", " << text_expr(nickname_col) << ", "
      << int_expr(create_col) << ", " << int_expr(type_col) << ", " << hex_expr(content_col)
      << ", " << hex_expr(raw_col) << " from " << quote_identifier(table) << " order by "
      << order_expr << " limit " << limit << ";";

  const auto output = run_sqlite(db_path, sql.str());
  std::vector<ksana::core::moment_post> posts;
  std::istringstream stream(output);
  std::string line;
  while (std::getline(stream, line)) {
    const auto parts = split_tab(trim_line(line));
    if (parts.size() < 8) {
      continue;
    }

    ksana::core::moment_row row{};
    row.id = parts[0];
    row.tid = parts[1];
    row.username = parts[2];
    row.nickname = parts[3];
    row.create_time = parse_i64(parts[4]);
    row.type = parse_int(parts[5]);
    row.content_desc = hex_to_text(parts[6]);
    row.raw_xml = hex_to_text(parts[7]);

    posts.push_back(ksana::core::parse_moment_row(row));
  }

  return posts;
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
    output << '}';
  }
  output << "]}";
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: export_moments <sns.sqlite> [limit]\n";
    return 2;
  }

  int limit = 50;
  if (argc >= 3) {
    limit = std::max(1, parse_int(argv[2]));
  }

  try {
    const auto posts = load_moments(argv[1], limit);
    std::cout << "[\n";
    for (std::size_t index = 0; index < posts.size(); ++index) {
      std::cout << "  ";
      write_post_json(std::cout, posts[index]);
      std::cout << (index + 1 == posts.size() ? "\n" : ",\n");
    }
    std::cout << "]\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "export_moments failed: " << error.what() << '\n';
    return 1;
  }
}
