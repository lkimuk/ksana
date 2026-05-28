#include <ksana/core/moment.h>

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <objbase.h>
#include <urlmon.h>
#include <windows.h>
#include <winhttp.h>
#endif

namespace ksana::core {

namespace {

std::string trim(std::string_view text) {
  const auto first = std::find_if_not(text.begin(), text.end(), [](char value) {
    return std::isspace(static_cast<unsigned char>(value)) != 0;
  });
  const auto last = std::find_if_not(text.rbegin(), text.rend(), [](char value) {
    return std::isspace(static_cast<unsigned char>(value)) != 0;
  }).base();
  if (first >= last) {
    return {};
  }
  return std::string(first, last);
}

std::string regex_first(std::string_view text, const std::regex& pattern) {
  std::cmatch match;
  if (!std::regex_search(text.data(), text.data() + text.size(), match, pattern) ||
      match.size() < 2) {
    return {};
  }
  return decode_xml_text(match[1].str());
}

std::string tag_value(std::string_view xml, std::string_view name) {
  const std::regex pattern(
    "<" + std::string(name) + R"(\b[^>]*>([^<]*?)</)" + std::string(name) + ">", std::regex::icase);
  return trim(regex_first(xml, pattern));
}

std::string block_value(std::string_view xml, std::string_view name) {
  const std::regex pattern(
    "<" + std::string(name) + R"(\b[^>]*>([\s\S]*?)</)" + std::string(name) + ">",
    std::regex::icase);
  return trim(regex_first(xml, pattern));
}

std::string attr_value(std::string_view text, std::string_view name) {
  const std::regex pattern(std::string(name) + R"(\s*=\s*["']([\s\S]*?)["'])", std::regex::icase);
  return trim(regex_first(text, pattern));
}

std::string first_present(std::initializer_list<std::string> values) {
  for (auto value : values) {
    value = trim(value);
    if (!value.empty()) {
      return value;
    }
  }
  return {};
}

template<typename Number>
std::optional<Number> parse_number(std::string_view text) {
  const auto value = trim(text);
  if (value.empty()) {
    return std::nullopt;
  }

  Number number{};
  const auto* begin = value.data();
  const auto* end = value.data() + value.size();
  const auto result = std::from_chars(begin, end, number);
  if (result.ec != std::errc{} || result.ptr != end) {
    return std::nullopt;
  }
  return number;
}

template<typename Number>
Number parse_number_or(std::string_view text, Number fallback) {
  return parse_number<Number>(text).value_or(fallback);
}

std::optional<double> parse_double(std::string_view text) { return parse_number<double>(text); }

int parse_int(std::string_view text) { return parse_number_or<int>(text, 0); }

std::int64_t parse_i64(std::string_view text) { return parse_number_or<std::int64_t>(text, 0); }

std::string sql_literal(std::string_view value) {
  std::string output = "'";
  for (const char ch : value) {
    if (ch == '\'') {
      output += "''";
    }
    else {
      output.push_back(ch);
    }
  }
  output += "'";
  return output;
}

std::string quote_identifier(std::string_view name) {
  std::string output = "\"";
  for (const char value : name) {
    if (value == '"') {
      output += "\"\"";
    }
    else {
      output.push_back(value);
    }
  }
  output += '"';
  return output;
}

std::optional<unsigned int> parse_unsigned_int(
  std::string_view text, int base = 10, unsigned int max = ~0u) {
  unsigned int value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value, base);
  if (result.ec != std::errc{} || result.ptr != end || value > max) {
    return std::nullopt;
  }
  return value;
}

std::string hex_text(std::string_view hex) {
  if (hex.size() % 2 != 0) {
    return {};
  }

  std::string output;
  output.reserve(hex.size() / 2);
  for (std::size_t index = 0; index < hex.size(); index += 2) {
    const auto value = parse_unsigned_int(hex.substr(index, 2), 16, 0xff);
    if (!value) {
      return {};
    }
    if (*value != 0) {
      output.push_back(static_cast<char>(*value));
    }
  }
  return output;
}

class sqlite_database {
public:
  explicit sqlite_database(const std::filesystem::path& db_path) {
    sqlite3* handle = nullptr;
    if (sqlite3_open_v2(db_path.string().c_str(), &handle, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK) {
      std::string message = handle != nullptr ? sqlite3_errmsg(handle) : "failed to open sqlite";
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      throw std::runtime_error(message);
    }
    db_.reset(handle);
  }

  sqlite_database(const sqlite_database&) = delete;
  sqlite_database& operator=(const sqlite_database&) = delete;

  std::vector<std::vector<std::string>> rows(const std::string& sql) const {
    sqlite_statement statement(*db_, sql);
    return statement.rows();
  }

  template<typename Handler>
  void for_each_row(const std::string& sql, Handler&& handler) const {
    sqlite_statement statement(*db_, sql);
    statement.for_each_row(std::forward<Handler>(handler));
  }

private:
  struct database_deleter {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
  };

  using database_handle = std::unique_ptr<sqlite3, database_deleter>;

  class sqlite_statement {
  public:
    sqlite_statement(sqlite3& db, const std::string& sql) : db_(db) {
      sqlite3_stmt* statement = nullptr;
      if (sqlite3_prepare_v2(&db_, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(&db_));
      }
      statement_.reset(statement);
    }

    std::vector<std::vector<std::string>> rows() {
      std::vector<std::vector<std::string>> result;
      for_each_row([&](std::vector<std::string> row) { result.push_back(std::move(row)); });
      return result;
    }

    template<typename Handler>
    void for_each_row(Handler&& handler) {
      while (true) {
        const int step = sqlite3_step(statement_.get());
        if (step == SQLITE_DONE) {
          return;
        }
        if (step != SQLITE_ROW) {
          throw std::runtime_error(sqlite3_errmsg(&db_));
        }

        std::vector<std::string> row;
        const int column_count = sqlite3_column_count(statement_.get());
        row.reserve(static_cast<std::size_t>(column_count));
        for (int column = 0; column < column_count; ++column) {
          row.push_back(column_text(column));
        }
        handler(std::move(row));
      }
    }

  private:
    std::string column_text(int column) const {
      const auto* text = sqlite3_column_text(statement_.get(), column);
      const auto size = sqlite3_column_bytes(statement_.get(), column);
      if (text == nullptr || size <= 0) {
        return {};
      }
      return std::string(reinterpret_cast<const char*>(text), static_cast<std::size_t>(size));
    }

    struct statement_deleter {
      void operator()(sqlite3_stmt* statement) const noexcept { sqlite3_finalize(statement); }
    };

    sqlite3& db_;
    std::unique_ptr<sqlite3_stmt, statement_deleter> statement_;
  };

  database_handle db_;
};

std::set<std::string> load_columns(const sqlite_database& sqlite, std::string_view table) {
  std::set<std::string> columns;
  for (const auto& parts :
    sqlite.rows(std::format("pragma table_info({});", quote_identifier(table)))) {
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

std::string int_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", 0)" : "0";
}

std::string text_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", '')" : "''";
}

std::string hex_expr(const std::optional<std::string>& column) {
  return column ? "hex(coalesce(" + quote_identifier(*column) + ", ''))" : "''";
}

struct moment_table_columns {
  std::optional<std::string> id;
  std::optional<std::string> tid;
  std::optional<std::string> username;
  std::optional<std::string> nickname;
  std::optional<std::string> create_time;
  std::optional<std::string> type;
  std::optional<std::string> content_desc;
  std::optional<std::string> raw_xml;
};

moment_table_columns detect_moment_table_columns(const std::set<std::string>& columns) {
  return {
    .id = first_column(columns, {"snsId", "SnsId", "sns_id", "id", "Id", "tid"}),
    .tid = first_column(columns, {"tid", "Tid", "snsId", "SnsId", "sns_id", "id"}),
    .username =
      first_column(columns, {"userName", "username", "UserName", "strUserName", "user_name"}),
    .nickname = first_column(columns, {"nickName", "nickname", "NickName", "displayName"}),
    .create_time =
      first_column(columns, {"createTime", "CreateTime", "createtime", "create_time", "timestamp"}),
    .type = first_column(columns, {"type", "Type", "contentType", "ContentType"}),
    .content_desc =
      first_column(columns, {"contentDesc", "ContentDesc", "content_desc", "description", "desc"}),
    .raw_xml = first_column(columns,
      {"rawXml",
        "RawXml",
        "xml",
        "XML",
        "objectDesc",
        "ObjectDesc",
        "content",
        "Content",
        "pack_info_buf",
        "PackInfoBuf",
        "attrBuf",
        "AttrBuf",
        "buffer",
        "Buffer"}),
  };
}

struct selected_moment_row {
  static constexpr std::size_t column_count = 8;
  static constexpr std::size_t id = 0;
  static constexpr std::size_t tid = 1;
  static constexpr std::size_t username = 2;
  static constexpr std::size_t nickname = 3;
  static constexpr std::size_t create_time = 4;
  static constexpr std::size_t type = 5;
  static constexpr std::size_t content_desc_hex = 6;
  static constexpr std::size_t raw_xml_hex = 7;
};

std::optional<std::size_t> multiply_limit(std::size_t value, std::size_t multiplier) {
  if (multiplier != 0 && value > std::numeric_limits<std::size_t>::max() / multiplier) {
    return std::nullopt;
  }
  return value * multiplier;
}

std::optional<std::size_t> sql_scan_limit(
  const moment_table_columns& columns, const moment_export_options& options) {
  if (!options.limit) {
    return std::nullopt;
  }
  if (!options.username || columns.username) {
    return options.limit;
  }
  return multiply_limit(*options.limit, 50);
}

moment_row parse_moment_row_parts(const std::vector<std::string>& parts) {
  moment_row row{};
  row.id = parts[selected_moment_row::id];
  row.tid = parts[selected_moment_row::tid];
  row.username = parts[selected_moment_row::username];
  row.nickname = parts[selected_moment_row::nickname];
  row.create_time = parse_i64(parts[selected_moment_row::create_time]);
  row.type = parse_int(parts[selected_moment_row::type]);
  row.content_desc = hex_text(parts[selected_moment_row::content_desc_hex]);
  row.raw_xml = hex_text(parts[selected_moment_row::raw_xml_hex]);
  return row;
}

std::string moment_export_sql(
  const moment_table_columns& columns, const moment_export_options& options) {
  constexpr std::string_view table = "SnsTimeLine";
  const auto order_expr =
    columns.create_time ? quote_identifier(*columns.create_time) + " desc" : "rowid desc";
  const auto where_expr =
    options.username && columns.username
      ? " where " + quote_identifier(*columns.username) + " = " + sql_literal(*options.username)
      : std::string{};
  const auto scan_limit = sql_scan_limit(columns, options);
  const auto limit_expr = scan_limit ? " limit " + std::to_string(*scan_limit) : std::string{};
  return std::format("select {}, {}, {}, {}, {}, {}, {}, {} from {}{} order by {}{};",
    text_expr(columns.id),
    text_expr(columns.tid),
    text_expr(columns.username),
    text_expr(columns.nickname),
    int_expr(columns.create_time),
    int_expr(columns.type),
    hex_expr(columns.content_desc),
    hex_expr(columns.raw_xml),
    quote_identifier(table),
    where_expr,
    order_expr,
    limit_expr);
}

std::vector<moment_post> load_moments_from_database(const moment_export_options& options) {
  if (options.sns_db_path.empty()) {
    throw std::invalid_argument("sns_db_path is required");
  }

  constexpr std::string_view table = "SnsTimeLine";
  const sqlite_database sqlite(options.sns_db_path);
  const auto columns = load_columns(sqlite, table);
  if (columns.empty()) {
    throw std::runtime_error("SnsTimeLine table not found or has no visible columns");
  }

  const auto table_columns = detect_moment_table_columns(columns);
  std::vector<moment_post> posts;
  const auto sql = moment_export_sql(table_columns, options);
  sqlite.for_each_row(sql, [&](const std::vector<std::string>& parts) {
    if (parts.size() < selected_moment_row::column_count) {
      return;
    }

    auto post = parse_moment_row(parse_moment_row_parts(parts));
    if (options.username && post.username != *options.username) {
      return;
    }
    posts.push_back(std::move(post));
  });

  std::stable_sort(posts.begin(), posts.end(), [](const auto& left, const auto& right) {
    return left.create_time > right.create_time;
  });
  if (options.limit && posts.size() > *options.limit) {
    posts.resize(*options.limit);
  }
  return posts;
}

class xml_reader {
public:
  explicit xml_reader(std::string_view xml) : xml_(xml) {}

  std::string tag(std::string_view name) const { return tag_value(xml_, name); }
  std::string block(std::string_view name) const { return block_value(xml_, name); }
  std::string_view view() const noexcept { return xml_; }

  std::string first_tag(std::initializer_list<std::string_view> names) const {
    for (const auto name : names) {
      auto value = trim(tag(name));
      if (!value.empty()) {
        return value;
      }
    }
    return {};
  }

private:
  std::string_view xml_;
};

class attribute_reader {
public:
  explicit attribute_reader(std::string_view attrs) : attrs_(attrs) {}

  std::string get(std::string_view name) const { return attr_value(attrs_, name); }

private:
  std::string_view attrs_;
};

std::vector<std::string> collect_blocks(
  std::string_view xml, std::string_view list_name, std::string_view item_names) {
  std::vector<std::string> blocks;
  const std::regex list_pattern(
    "<" + std::string(list_name) + R"(\b[^>]*>([\s\S]*?)</)" + std::string(list_name) + ">",
    std::regex::icase);
  std::cmatch list_match;
  if (!std::regex_search(xml.data(), xml.data() + xml.size(), list_match, list_pattern) ||
      list_match.size() < 2) {
    return blocks;
  }
  const auto list_xml = list_match[1].str();

  const std::regex item_pattern("<(?:" + std::string(item_names) + R"()\b[^>]*>([\s\S]*?)</(?:)" +
                                  std::string(item_names) + ")>",
    std::regex::icase);
  for (std::sregex_iterator iter(list_xml.begin(), list_xml.end(), item_pattern), end; iter != end;
    ++iter) {
    if (iter->size() >= 2) {
      blocks.push_back((*iter)[1].str());
    }
  }
  return blocks;
}

std::vector<std::string> collect_blocks(
  const xml_reader& xml, std::string_view list_name, std::string_view item_names) {
  return collect_blocks(xml.view(), list_name, item_names);
}

bool starts_with_ignore_case(std::string_view text, std::size_t position, std::string_view prefix) {
  if (position > text.size() || prefix.size() > text.size() - position) {
    return false;
  }
  for (std::size_t index = 0; index < prefix.size(); ++index) {
    const auto left = static_cast<unsigned char>(text[position + index]);
    const auto right = static_cast<unsigned char>(prefix[index]);
    if (std::tolower(left) != std::tolower(right)) {
      return false;
    }
  }
  return true;
}

bool is_xml_name_character(char value) {
  const auto ch = static_cast<unsigned char>(value);
  return std::isalnum(ch) != 0 || value == '_' || value == '-' || value == ':';
}

std::vector<moment_comment_emoji> parse_comment_emojis(std::string_view xml) {
  std::vector<moment_comment_emoji> emojis;
  constexpr std::string_view tag_name = "<emoji";
  std::size_t position = 0;
  while ((position = xml.find('<', position)) != std::string_view::npos) {
    if (!starts_with_ignore_case(xml, position, tag_name)) {
      ++position;
      continue;
    }

    const auto after_name = position + tag_name.size();
    if (after_name < xml.size() && is_xml_name_character(xml[after_name])) {
      ++position;
      continue;
    }

    const auto tag_end = xml.find('>', after_name);
    if (tag_end == std::string_view::npos) {
      break;
    }

    const attribute_reader attrs(xml.substr(after_name, tag_end - after_name));
    moment_comment_emoji emoji{};
    emoji.url = first_present({attrs.get("cdnurl"), attrs.get("url"), attrs.get("thumburl")});
    emoji.md5 = first_present({attrs.get("md5"), attrs.get("androidmd5")});
    emoji.encrypt_url = attrs.get("encrypturl");
    emoji.aes_key = attrs.get("aeskey");
    emoji.width = parse_int(attrs.get("width"));
    emoji.height = parse_int(attrs.get("height"));
    if (!emoji.url.empty() || !emoji.md5.empty() || !emoji.encrypt_url.empty() ||
        !emoji.aes_key.empty() || emoji.width != 0 || emoji.height != 0) {
      emojis.push_back(std::move(emoji));
    }
    position = tag_end + 1;
  }
  return emojis;
}

class moment_post_parser {
public:
  static moment_post parse(std::string_view raw_xml) {
    const xml_reader reader(raw_xml);
    moment_post post{};
    post.raw_xml = std::string(raw_xml);
    post.content_desc = reader.first_tag({"contentDesc", "ContentDesc", "content", "desc"});
    post.link_title = reader.first_tag({"title", "linkTitle"});
    post.link_url = reader.first_tag({"contentUrl", "linkUrl", "linkUrl2", "objectUrl"});
    post.username = reader.tag("username");
    post.create_time = parse_i64(reader.tag("createTime"));
    post.type = parse_int(reader.tag("type"));
    post.nickname = reader.first_tag({"nickname", "nickName"});
    parse_media(post, raw_xml);
    parse_likes(post, raw_xml);
    parse_comments(post, raw_xml);
    parse_location(post, raw_xml);
    return post;
  }

private:
  static std::optional<moment_live_photo> parse_live_photo(std::string_view media_xml) {
    const auto live_block = block_value(media_xml, "live");
    if (live_block.empty()) {
      return std::nullopt;
    }

    const xml_reader live_xml(live_block);
    moment_live_photo live{};
    live.video_url = live_xml.first_tag({"videoUrl", "videourl", "url", "fileUrl", "fileurl"});
    live.md5 = live_xml.tag("md5");
    live.file_id = live_xml.first_tag({"fileid", "fileId"});
    live.size = parse_i64(live_xml.tag("size"));
    live.hd_md5 = live_xml.first_tag({"hdmd5", "hdMd5"});
    live.hd_file_id = live_xml.first_tag({"hdfileid", "hdFileId"});
    live.hd_size = parse_i64(live_xml.tag("hdsize"));
    live.duration = parse_int(live_xml.tag("duration"));
    live.still_image_time_ms =
      parse_int(live_xml.first_tag({"stillimagetimems", "stillImageTimeMs"}));

    if (live.video_url.empty() && live.md5.empty() && live.file_id.empty() && live.size == 0 &&
        live.hd_md5.empty() && live.hd_file_id.empty() && live.hd_size == 0 && live.duration == 0 &&
        live.still_image_time_ms == 0) {
      return std::nullopt;
    }
    if (!live.video_url.empty()) {
      live.video_url = normalize_sns_media_url(live.video_url, {}, true);
    }
    return live;
  }

  static void parse_media(moment_post& post, std::string_view xml) {
    const std::regex pattern(R"(<media\b([^>]*)>([\s\S]*?)</media>)", std::regex::icase);
    for (std::cregex_iterator iter(xml.data(), xml.data() + xml.size(), pattern), end; iter != end;
      ++iter) {
      const auto attrs = (*iter)[1].str();
      const auto body = (*iter)[2].str();
      const xml_reader body_xml(body);
      const attribute_reader media_attrs(attrs);

      moment_media media{};
      media.url = first_present({body_xml.tag("url"), media_attrs.get("url")});
      media.thumb =
        first_present({body_xml.tag("thumb"), body_xml.tag("thumburl"), media_attrs.get("thumb")});
      media.md5 = first_present({body_xml.tag("md5"), media_attrs.get("md5")});
      media.token = first_present({body_xml.tag("token"), media_attrs.get("token")});
      media.key = first_present({body_xml.tag("key"), media_attrs.get("key")});
      media.enc_idx =
        first_present({body_xml.tag("encIdx"), body_xml.tag("enc_idx"), media_attrs.get("encIdx")});
      media.type = parse_int(first_present({body_xml.tag("type"), media_attrs.get("type")}));
      media.width = parse_int(first_present({body_xml.tag("width"), media_attrs.get("width")}));
      media.height = parse_int(first_present({body_xml.tag("height"), media_attrs.get("height")}));
      media.size = parse_i64(
        first_present({body_xml.tag("size"), body_xml.tag("totalSize"), media_attrs.get("size")}));
      media.live = parse_live_photo(body);

      if (!media.url.empty()) {
        media.url =
          normalize_sns_media_url(media.url, media.token, post.type == 15 || media.type == 6);
      }
      if (!media.thumb.empty()) {
        media.thumb = normalize_sns_media_url(media.thumb, media.token, false);
      }

      if (!media.url.empty() || !media.thumb.empty() || !media.md5.empty()) {
        post.media.push_back(std::move(media));
      }
    }
  }

  static void parse_likes(moment_post& post, std::string_view xml) {
    const xml_reader reader(xml);
    for (const auto* list_name : {"LikeUserList", "likeUserList", "likeList", "like_user_list"}) {
      const auto blocks = collect_blocks(reader, list_name, "LikeUser|likeUser|user_comment");
      if (blocks.empty()) {
        continue;
      }
      for (const auto& block : blocks) {
        const xml_reader like_xml(block);
        moment_like like{};
        like.username = like_xml.tag("username");
        like.nickname = like_xml.first_tag({"nickname", "nickName"});
        if (!like.username.empty() || !like.nickname.empty()) {
          post.likes.push_back(std::move(like));
        }
      }
      return;
    }
  }

  static void parse_comments(moment_post& post, std::string_view xml) {
    const xml_reader reader(xml);
    for (const auto* list_name :
      {"CommentUserList", "commentUserList", "commentList", "comment_user_list"}) {
      const auto blocks =
        collect_blocks(reader, list_name, "CommentUser|commentUser|comment|user_comment");
      if (blocks.empty()) {
        continue;
      }
      for (const auto& block : blocks) {
        const xml_reader comment_xml(block);
        moment_comment comment{};
        comment.id = comment_xml.first_tag({"cmtid", "commentId", "id"});
        comment.username = comment_xml.tag("username");
        comment.nickname = comment_xml.first_tag({"nickname", "nickName"});
        comment.content = comment_xml.first_tag({"content", "comment"});
        comment.ref_comment_id = comment_xml.first_tag({"refCommentId", "ref_cmtid"});
        comment.ref_username = comment_xml.first_tag({"refUsername", "replyUsername"});
        comment.ref_nickname = comment_xml.first_tag({"refNickname", "replyNickname"});
        comment.emojis = parse_comment_emojis(block);
        if (!comment.id.empty() || !comment.nickname.empty() || !comment.content.empty() ||
            !comment.emojis.empty()) {
          post.comments.push_back(std::move(comment));
        }
      }
      return;
    }
  }

  static void parse_location(moment_post& post, std::string_view xml) {
    const std::regex pattern(R"(<location\b([^>]*)>)", std::regex::icase);
    std::cmatch match;
    const bool has_location_tag =
      std::regex_search(xml.data(), xml.data() + xml.size(), match, pattern);
    const std::string attrs =
      has_location_tag && match.size() >= 2 ? match[1].str() : std::string{};
    const xml_reader reader(xml);
    const attribute_reader location_attrs(attrs);

    moment_location location{};
    location.latitude = parse_double(first_present({location_attrs.get("latitude"),
      location_attrs.get("x"),
      reader.tag("latitude"),
      reader.tag("x")}));
    location.longitude = parse_double(first_present({location_attrs.get("longitude"),
      location_attrs.get("y"),
      reader.tag("longitude"),
      reader.tag("y")}));
    location.city = first_present({location_attrs.get("city"), reader.tag("city")});
    location.country = first_present({location_attrs.get("country"), reader.tag("country")});
    location.poi_name = first_present({location_attrs.get("poiName"),
      location_attrs.get("poiname"),
      reader.tag("poiName"),
      reader.tag("poiname")});
    location.poi_address = first_present({location_attrs.get("poiAddress"),
      location_attrs.get("poiaddress"),
      reader.tag("poiAddress"),
      reader.tag("poiaddress")});
    location.poi_address_name = first_present({location_attrs.get("poiAddressName"),
      location_attrs.get("poiaddressname"),
      reader.tag("poiAddressName"),
      reader.tag("poiaddressname")});
    location.label = first_present({location_attrs.get("label"), reader.tag("label")});

    if (location.latitude || location.longitude || !location.city.empty() ||
        !location.country.empty() || !location.poi_name.empty() || !location.label.empty()) {
      post.location = std::move(location);
    }
  }
};

bool starts_with(std::string_view text, std::string_view prefix) {
  return text.size() >= prefix.size() && text.substr(0, prefix.size()) == prefix;
}

std::string percent_decode(std::string_view text) {
  std::string output;
  output.reserve(text.size());
  for (std::size_t index = 0; index < text.size(); ++index) {
    if (text[index] == '%' && index + 2 < text.size()) {
      const auto value = parse_unsigned_int(text.substr(index + 1, 2), 16, 0xff);
      if (value) {
        output.push_back(static_cast<char>(*value));
        index += 2;
        continue;
      }
    }
    output.push_back(text[index]);
  }
  return output;
}

std::filesystem::path file_url_path(std::string_view url) {
  std::string path = percent_decode(url.substr(std::string_view("file://").size()));
  if (path.size() >= 3 && path[0] == '/' && path[2] == ':') {
    path.erase(path.begin());
  }
#ifdef _WIN32
  if (!path.empty() && path[0] != '/' && !(path.size() >= 2 && path[1] == ':')) {
    path = "//" + path;
  }
#endif
  return std::filesystem::path(path);
}

std::vector<std::byte> read_file_bytes(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open media source: " + path.string());
  }

  input.seekg(0, std::ios::end);
  const auto size = input.tellg();
  if (size < 0) {
    throw std::runtime_error("failed to measure media source: " + path.string());
  }
  input.seekg(0, std::ios::beg);

  std::vector<std::byte> bytes(static_cast<std::size_t>(size));
  if (!bytes.empty()) {
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }
  if (!input) {
    throw std::runtime_error("failed to read media source: " + path.string());
  }
  return bytes;
}

#ifdef _WIN32
std::wstring widen_utf8(std::string_view text) {
  if (text.empty()) {
    return {};
  }
  const int size = MultiByteToWideChar(
    CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
  if (size <= 0) {
    throw std::runtime_error("failed to decode UTF-8 URL");
  }
  std::wstring output(static_cast<std::size_t>(size), L'\0');
  MultiByteToWideChar(
    CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), output.data(), size);
  return output;
}

class winhttp_exception : public std::runtime_error {
public:
  winhttp_exception(DWORD code, std::string_view action)
      : std::runtime_error(std::string(action) + " (WinHTTP error " + std::to_string(code) + ")"),
        code_(code) {}

  DWORD code() const noexcept { return code_; }

private:
  DWORD code_ = 0;
};

[[noreturn]] void throw_winhttp_error(std::string_view action) {
  throw winhttp_exception(GetLastError(), action);
}

void configure_secure_protocols(HINTERNET session) {
  DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
  protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
#endif
  WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
}

class winhttp_handle {
public:
  winhttp_handle() = default;
  explicit winhttp_handle(HINTERNET handle) : handle_(handle) {}
  ~winhttp_handle() {
    if (handle_ != nullptr) {
      WinHttpCloseHandle(handle_);
    }
  }

  winhttp_handle(const winhttp_handle&) = delete;
  winhttp_handle& operator=(const winhttp_handle&) = delete;

  winhttp_handle(winhttp_handle&& other) noexcept
      : handle_(std::exchange(other.handle_, nullptr)) {}
  winhttp_handle& operator=(winhttp_handle&& other) noexcept {
    if (this != &other) {
      if (handle_ != nullptr) {
        WinHttpCloseHandle(handle_);
      }
      handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
  }

  HINTERNET get() const noexcept { return handle_; }
  explicit operator bool() const noexcept { return handle_ != nullptr; }

private:
  HINTERNET handle_ = nullptr;
};

class com_apartment {
public:
  com_apartment() {
    const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    initialized_ = SUCCEEDED(result);
    if (FAILED(result) && result != RPC_E_CHANGED_MODE) {
      throw std::runtime_error(
        std::format("failed to initialize COM: 0x{:08X}", static_cast<unsigned int>(result)));
    }
  }

  ~com_apartment() {
    if (initialized_) {
      CoUninitialize();
    }
  }

  com_apartment(const com_apartment&) = delete;
  com_apartment& operator=(const com_apartment&) = delete;

private:
  bool initialized_ = false;
};

struct com_stream_deleter {
  void operator()(IStream* stream) const noexcept {
    if (stream != nullptr) {
      stream->Release();
    }
  }
};

std::vector<std::byte> read_urlmon_url_bytes(std::string_view url) {
  const com_apartment apartment;
  const auto wide_url = widen_utf8(url);

  IStream* raw_stream = nullptr;
  const HRESULT open_result =
    URLOpenBlockingStreamW(nullptr, wide_url.c_str(), &raw_stream, 0, nullptr);
  if (FAILED(open_result)) {
    throw std::runtime_error(std::format(
      "URLMon failed to open media URL: 0x{:08X}", static_cast<unsigned int>(open_result)));
  }
  std::unique_ptr<IStream, com_stream_deleter> stream(raw_stream);

  std::vector<std::byte> bytes;
  std::array<char, 8192> buffer{};
  while (true) {
    ULONG read = 0;
    const HRESULT read_result =
      stream->Read(buffer.data(), static_cast<ULONG>(buffer.size()), &read);
    if (FAILED(read_result)) {
      throw std::runtime_error(std::format(
        "URLMon failed to read media URL: 0x{:08X}", static_cast<unsigned int>(read_result)));
    }
    if (read == 0) {
      break;
    }

    const auto offset = bytes.size();
    bytes.resize(offset + read);
    std::memcpy(bytes.data() + offset, buffer.data(), read);
  }
  return bytes;
}

std::vector<std::byte> read_winhttp_url_bytes(std::string_view url) {
  const auto wide_url = widen_utf8(url);

  URL_COMPONENTS parts{};
  parts.dwStructSize = sizeof(parts);
  parts.dwSchemeLength = static_cast<DWORD>(-1);
  parts.dwHostNameLength = static_cast<DWORD>(-1);
  parts.dwUrlPathLength = static_cast<DWORD>(-1);
  parts.dwExtraInfoLength = static_cast<DWORD>(-1);
  if (!WinHttpCrackUrl(wide_url.c_str(), static_cast<DWORD>(wide_url.size()), 0, &parts)) {
    throw_winhttp_error("failed to parse media URL");
  }

  const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
  if (!secure && parts.nScheme != INTERNET_SCHEME_HTTP) {
    throw std::runtime_error("unsupported media URL scheme");
  }

  const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
  std::wstring path = parts.dwUrlPathLength > 0 && parts.lpszUrlPath != nullptr
                        ? std::wstring(parts.lpszUrlPath, parts.dwUrlPathLength)
                        : L"/";
  if (parts.dwExtraInfoLength > 0 && parts.lpszExtraInfo != nullptr) {
    path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
  }

  winhttp_handle session(WinHttpOpen(L"ksana/1.0",
#ifdef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
    WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
#else
    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
#endif
    WINHTTP_NO_PROXY_NAME,
    WINHTTP_NO_PROXY_BYPASS,
    0));
  if (!session) {
    throw_winhttp_error("failed to open WinHTTP session");
  }
  configure_secure_protocols(session.get());

  winhttp_handle connection(WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0));
  if (!connection) {
    throw_winhttp_error("failed to connect media host");
  }

  winhttp_handle request(WinHttpOpenRequest(connection.get(),
    L"GET",
    path.c_str(),
    nullptr,
    WINHTTP_NO_REFERER,
    WINHTTP_DEFAULT_ACCEPT_TYPES,
    secure ? WINHTTP_FLAG_SECURE : 0));
  if (!request) {
    throw_winhttp_error("failed to open media request");
  }

  if (!WinHttpSendRequest(
        request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
    throw_winhttp_error("failed to send media request");
  }
  if (!WinHttpReceiveResponse(request.get(), nullptr)) {
    throw_winhttp_error("failed to receive media response");
  }

  DWORD status = 0;
  DWORD status_size = sizeof(status);
  if (!WinHttpQueryHeaders(request.get(),
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        &status,
        &status_size,
        WINHTTP_NO_HEADER_INDEX)) {
    throw_winhttp_error("failed to read media response status");
  }
  if (status < 200 || status >= 300) {
    throw std::runtime_error("media server returned HTTP " + std::to_string(status));
  }

  std::vector<std::byte> bytes;
  while (true) {
    DWORD available = 0;
    if (!WinHttpQueryDataAvailable(request.get(), &available)) {
      throw_winhttp_error("failed to query media response");
    }
    if (available == 0) {
      break;
    }

    const auto offset = bytes.size();
    bytes.resize(offset + available);
    DWORD read = 0;
    if (!WinHttpReadData(request.get(), bytes.data() + offset, available, &read)) {
      throw_winhttp_error("failed to read media response");
    }
    bytes.resize(offset + read);
  }
  return bytes;
}

std::vector<std::byte> read_http_url_bytes(std::string_view url) {
  try {
    return read_winhttp_url_bytes(url);
  }
  catch (const winhttp_exception&) {
    if (starts_with(url, "https://")) {
      return read_urlmon_url_bytes(url);
    }
    throw;
  }
}
#else
std::vector<std::byte> read_http_url_bytes(std::string_view) {
  throw std::runtime_error("HTTP media download is only supported on Windows in this build");
}
#endif

std::vector<std::byte> read_url_bytes(std::string_view url) {
  if (starts_with(url, "file://")) {
    return read_file_bytes(file_url_path(url));
  }
  if (starts_with(url, "http://") || starts_with(url, "https://")) {
    return read_http_url_bytes(url);
  }

  const std::filesystem::path local_path{std::string(url)};
  if (std::filesystem::exists(local_path)) {
    return read_file_bytes(local_path);
  }
  throw std::runtime_error("unsupported media URL: " + std::string(url));
}

std::optional<std::string> insecure_http_fallback_url(std::string_view url) {
  if (!starts_with(url, "https://")) {
    return std::nullopt;
  }
  std::string fallback(url);
  fallback.replace(0, std::string_view("https://").size(), "http://");
  return fallback;
}

std::vector<std::byte> read_url_bytes(
  std::string_view url, const moment_media_download_options& options) {
  try {
    return read_url_bytes(url);
  }
  catch (const std::exception& error) {
    const auto fallback = options.allow_insecure_http_fallback ? insecure_http_fallback_url(url)
                                                               : std::optional<std::string>{};
    if (!fallback) {
      throw;
    }

    try {
      return read_url_bytes(*fallback);
    }
    catch (const std::exception& fallback_error) {
      throw std::runtime_error(
        std::string(error.what()) + "; HTTP fallback failed: " + fallback_error.what());
    }
  }
}

std::string safe_filename_part(std::string_view text) {
  std::string output;
  output.reserve(text.size());
  for (const auto value : text) {
    const auto ch = static_cast<unsigned char>(value);
    output.push_back(
      std::isalnum(ch) != 0 || value == '.' || value == '-' || value == '_' ? value : '_');
  }
  while (!output.empty() && output.front() == '.') {
    output.erase(output.begin());
  }
  return output.empty() ? "moment" : output;
}

std::string extension_from_url(std::string_view url) {
  const auto query = url.find_first_of("?#");
  const auto clean = query == std::string_view::npos ? url : url.substr(0, query);
  const auto slash = clean.find_last_of("/\\");
  const auto filename = slash == std::string_view::npos ? clean : clean.substr(slash + 1);
  const auto dot = filename.find_last_of('.');
  if (dot == std::string_view::npos) {
    return ".bin";
  }
  const auto extension = filename.substr(dot);
  if (extension.size() < 2 || extension.size() > 8) {
    return ".bin";
  }
  for (const auto value : extension.substr(1)) {
    if (std::isalnum(static_cast<unsigned char>(value)) == 0) {
      return ".bin";
    }
  }
  return std::string(extension);
}

std::filesystem::path media_output_path(const moment_post& post,
  const moment_media& media,
  std::size_t index,
  moment_media_download_kind kind,
  std::string_view url,
  const std::filesystem::path& output_dir) {
  const auto base = first_present({media.md5, post.id, post.tid, "moment"});
  std::string filename = safe_filename_part(base) + "_" + std::to_string(index);
  if (kind == moment_media_download_kind::thumbnail) {
    filename += "_thumb";
  }
  else if (kind == moment_media_download_kind::live_video) {
    filename += "_live";
  }
  filename += extension_from_url(url);
  return output_dir / filename;
}

moment_media_download_status write_media_file(
  const std::filesystem::path& path, const std::vector<std::byte>& bytes, bool overwrite_existing) {
  std::error_code error;
  if (std::filesystem::exists(path, error) && !overwrite_existing) {
    return moment_media_download_status::skipped_existing;
  }

  std::filesystem::create_directories(path.parent_path());
  const auto temp_path = path.parent_path() / (path.filename().string() + ".tmp");
  {
    std::ofstream output(temp_path, std::ios::binary | std::ios::trunc);
    if (!output) {
      throw std::runtime_error("failed to open media output: " + temp_path.string());
    }
    if (!bytes.empty()) {
      output.write(
        reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    if (!output) {
      throw std::runtime_error("failed to write media output: " + temp_path.string());
    }
  }

  if (overwrite_existing) {
    std::filesystem::remove(path, error);
  }
  std::filesystem::rename(temp_path, path, error);
  if (error) {
    std::filesystem::remove(temp_path);
    throw std::runtime_error("failed to publish media output: " + error.message());
  }
  return moment_media_download_status::downloaded;
}

moment_media_download_result download_one_moment_media(const moment_post& post,
  const moment_media& media,
  std::size_t media_index,
  moment_media_download_kind kind,
  std::string_view url,
  const moment_media_download_options& options) {
  moment_media_download_result result{};
  result.media_index = media_index;
  result.kind = kind;
  result.url = std::string(url);
  result.path = media_output_path(post, media, media_index, kind, url, options.output_dir);

  try {
    if (trim(url).empty()) {
      throw std::invalid_argument("media URL is empty");
    }

    if (std::filesystem::exists(result.path) && !options.overwrite_existing) {
      result.status = moment_media_download_status::skipped_existing;
      result.byte_size = std::filesystem::file_size(result.path);
      return result;
    }

    const auto bytes = read_url_bytes(url, options);
    result.status = write_media_file(result.path, bytes, options.overwrite_existing);
    result.byte_size = bytes.size();
    if (result.status == moment_media_download_status::skipped_existing) {
      result.byte_size = std::filesystem::file_size(result.path);
    }
  }
  catch (const std::exception& error) {
    result.status = moment_media_download_status::failed;
    result.error = error.what();
  }
  return result;
}

} // namespace

std::string decode_xml_text(std::string_view text) {
  std::string output(text);
  const auto replace_all = [&](std::string_view from, std::string_view to) {
    std::size_t position = 0;
    while ((position = output.find(from, position)) != std::string::npos) {
      output.replace(position, from.size(), to);
      position += to.size();
    }
  };

  output = std::regex_replace(output, std::regex(R"(<!\[CDATA\[([\s\S]*?)\]\]>)"), "$1");
  replace_all("&amp;", "&");
  replace_all("&lt;", "<");
  replace_all("&gt;", ">");
  replace_all("&quot;", "\"");
  replace_all("&#39;", "'");
  replace_all("&apos;", "'");
  return output;
}

std::string normalize_sns_media_url(std::string_view url, std::string_view token, bool is_video) {
  std::string fixed(url);
  if (fixed.empty()) {
    return fixed;
  }

  if (fixed.rfind("http://", 0) == 0) {
    fixed.replace(0, 7, "https://");
  }
  if (!is_video) {
    fixed = std::regex_replace(fixed, std::regex(R"(/150($|\?))"), "/0$1");
  }
  if (token.empty() || fixed.find("token=") != std::string::npos) {
    return fixed;
  }

  if (is_video) {
    const auto query = fixed.find('?');
    if (query == std::string::npos) {
      return fixed + "?token=" + std::string(token) + "&idx=1";
    }
    return fixed.substr(0, query) + "?token=" + std::string(token) + "&idx=1&" +
           fixed.substr(query + 1);
  }

  return fixed + (fixed.find('?') == std::string::npos ? "?" : "&") +
         "token=" + std::string(token) + "&idx=1";
}

moment_post parse_moment_xml(std::string_view raw_xml) {
  return moment_post_parser::parse(raw_xml);
}

moment_post parse_moment_row(const moment_row& row) {
  auto post = parse_moment_xml(row.raw_xml);
  post.id = !row.id.empty() ? row.id : row.tid;
  post.tid = row.tid;
  if (!row.username.empty()) {
    post.username = row.username;
  }
  if (!row.nickname.empty()) {
    post.nickname = row.nickname;
  }
  if (row.create_time != 0) {
    post.create_time = row.create_time;
  }
  if (row.type != 0) {
    post.type = row.type;
  }
  if (!row.content_desc.empty() &&
      (post.content_desc.empty() || row.content_desc.find('<') == std::string::npos)) {
    post.content_desc = decode_xml_text(row.content_desc);
  }
  if (post.raw_xml.empty()) {
    post.raw_xml = row.raw_xml;
  }
  return post;
}

void export_moments(const moment_export_options& options, const moment_post_handler& handler) {
  for (auto& post : load_moments_from_database(options)) {
    handler(std::move(post));
  }
}

std::vector<moment_post> export_moments(const moment_export_options& options) {
  return load_moments_from_database(options);
}

std::vector<moment_media_download_result> download_moment_media(
  const moment_post& post, const moment_media_download_options& options) {
  if (options.output_dir.empty()) {
    throw std::invalid_argument("output_dir is required");
  }

  std::vector<moment_media_download_result> results;
  results.reserve(post.media.size() * (1 + (options.include_thumbnails ? 1 : 0) +
                                        (options.include_live_videos ? 1 : 0)));
  for (std::size_t index = 0; index < post.media.size(); ++index) {
    const auto& media = post.media[index];
    if (!media.url.empty()) {
      results.push_back(download_one_moment_media(
        post, media, index, moment_media_download_kind::media, media.url, options));
    }
    if (options.include_thumbnails && !media.thumb.empty()) {
      results.push_back(download_one_moment_media(
        post, media, index, moment_media_download_kind::thumbnail, media.thumb, options));
    }
    if (options.include_live_videos && media.live && !media.live->video_url.empty()) {
      results.push_back(download_one_moment_media(post,
        media,
        index,
        moment_media_download_kind::live_video,
        media.live->video_url,
        options));
    }
  }
  return results;
}

} // namespace ksana::core
