#include <ksana/ksana.h>

#include "example_support.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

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
  const auto sql = std::format("select {}, {}, {}, {}, {}, {}, {}, {} from {} order by {} limit {};",
    text_expr(id_col),
    text_expr(tid_col),
    text_expr(username_col),
    text_expr(nickname_col),
    int_expr(create_col),
    int_expr(type_col),
    hex_expr(content_col),
    hex_expr(raw_col),
    quote_identifier(table),
    order_expr,
    limit);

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
    limit = std::max(1, ksana::examples::number_parser::or_value<int>(argv[2], 0));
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
