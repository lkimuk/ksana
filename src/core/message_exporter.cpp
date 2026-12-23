#include <ksana/core/message_exporter.h>

#include <ksana/core/image_resource.h>

#include <sqlite3.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ksana::core {

namespace {

template<typename Number>
Number parse_or(std::string_view text, Number fallback) {
  Number value{};
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value);
  return result.ec == std::errc{} ? value : fallback;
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

std::optional<std::byte> hex_byte(std::string_view text) {
  if (text.size() != 2) {
    return std::nullopt;
  }

  const auto value = parse_unsigned_int(text, 16, 0xff);
  if (!value) {
    return std::nullopt;
  }
  return std::byte{static_cast<unsigned char>(*value)};
}

std::optional<std::vector<std::byte>> hex_bytes(std::string_view hex) {
  if (hex.size() % 2 != 0) {
    return std::nullopt;
  }

  std::vector<std::byte> output;
  output.reserve(hex.size() / 2);
  for (std::size_t index = 0; index < hex.size(); index += 2) {
    auto parsed = hex_byte(hex.substr(index, 2));
    if (!parsed) {
      return std::nullopt;
    }
    output.push_back(*parsed);
  }
  return output;
}

std::string hex_text(std::string_view hex) {
  const auto bytes = hex_bytes(hex);
  if (!bytes) {
    return {};
  }

  std::string output;
  output.reserve(bytes->size());
  for (const auto byte : *bytes) {
    const auto value = std::to_integer<unsigned char>(byte);
    if (value != 0) {
      output.push_back(static_cast<char>(value));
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

class proto_reader {
public:
  explicit proto_reader(std::span<const std::byte> bytes) : bytes_(bytes) {}

  bool done() const { return position_ == bytes_.size(); }

  bool read_key(std::uint32_t& field_number, std::uint8_t& wire_type) {
    std::uint64_t key = 0;
    if (!read_varint(key) || key == 0) {
      return false;
    }
    field_number = static_cast<std::uint32_t>(key >> 3);
    wire_type = static_cast<std::uint8_t>(key & 0x07);
    return true;
  }

  bool read_varint(std::uint64_t& value) {
    value = 0;
    for (int shift = 0; shift <= 63; shift += 7) {
      if (position_ >= bytes_.size()) {
        return false;
      }
      const auto byte = std::to_integer<unsigned char>(bytes_[position_++]);
      value |= static_cast<std::uint64_t>(byte & 0x7f) << shift;
      if ((byte & 0x80) == 0) {
        return true;
      }
    }
    return false;
  }

  bool read_bytes(std::span<const std::byte>& value) {
    std::uint64_t size = 0;
    if (!read_varint(size) || size > bytes_.size() - position_) {
      return false;
    }
    value = bytes_.subspan(position_, static_cast<std::size_t>(size));
    position_ += static_cast<std::size_t>(size);
    return true;
  }

  bool skip(std::uint8_t wire_type) {
    switch (wire_type) {
    case 0: {
      std::uint64_t ignored = 0;
      return read_varint(ignored);
    }
    case 1:
      return skip_fixed(8);
    case 2: {
      std::span<const std::byte> ignored;
      return read_bytes(ignored);
    }
    case 5:
      return skip_fixed(4);
    default:
      return false;
    }
  }

private:
  bool skip_fixed(std::size_t size) {
    if (size > bytes_.size() - position_) {
      return false;
    }
    position_ += size;
    return true;
  }

  std::span<const std::byte> bytes_;
  std::size_t position_ = 0;
};

std::string proto_text(std::span<const std::byte> bytes) {
  std::string text;
  text.reserve(bytes.size());
  for (const auto byte : bytes) {
    text.push_back(static_cast<char>(std::to_integer<unsigned char>(byte)));
  }
  return text;
}

struct contact_extra_profile {
  std::string province;
  std::string city;
};

contact_extra_profile parse_contact_extra_buffer(std::string_view ext_buffer_hex) {
  const auto ext_buffer = hex_bytes(ext_buffer_hex);
  if (!ext_buffer) {
    return {};
  }

  contact_extra_profile profile{};
  proto_reader reader{std::span<const std::byte>(*ext_buffer)};
  while (!reader.done()) {
    std::uint32_t field_number = 0;
    std::uint8_t wire_type = 0;
    if (!reader.read_key(field_number, wire_type)) {
      return profile;
    }

    if (wire_type == 2 && (field_number == 6 || field_number == 7)) {
      std::span<const std::byte> value;
      if (!reader.read_bytes(value)) {
        return profile;
      }
      if (field_number == 6) {
        profile.province = proto_text(value);
      }
      else {
        profile.city = proto_text(value);
      }
      continue;
    }

    if (!reader.skip(wire_type)) {
      return profile;
    }
  }
  return profile;
}

std::optional<chat_room_member_profile> parse_room_member_record(
  std::span<const std::byte> record) {
  proto_reader reader(record);
  chat_room_member_profile member{};

  while (!reader.done()) {
    std::uint32_t field_number = 0;
    std::uint8_t wire_type = 0;
    if (!reader.read_key(field_number, wire_type)) {
      return std::nullopt;
    }

    if (wire_type == 2 && (field_number == 1 || field_number == 2)) {
      std::span<const std::byte> value;
      if (!reader.read_bytes(value)) {
        return std::nullopt;
      }
      if (field_number == 1) {
        member.username = proto_text(value);
      }
      else {
        member.room_display_name = proto_text(value);
      }
      continue;
    }

    if (!reader.skip(wire_type)) {
      return std::nullopt;
    }
  }

  if (member.username.empty()) {
    return std::nullopt;
  }
  return member;
}

std::vector<chat_room_member_profile> parse_room_members_ext_buffer(
  std::string_view ext_buffer_hex) {
  const auto ext_buffer = hex_bytes(ext_buffer_hex);
  if (!ext_buffer) {
    return {};
  }

  std::vector<chat_room_member_profile> members;
  proto_reader reader{std::span<const std::byte>(*ext_buffer)};
  while (!reader.done()) {
    std::uint32_t field_number = 0;
    std::uint8_t wire_type = 0;
    if (!reader.read_key(field_number, wire_type)) {
      return members;
    }

    if (field_number == 1 && wire_type == 2) {
      std::span<const std::byte> record;
      if (!reader.read_bytes(record)) {
        return members;
      }
      if (auto member = parse_room_member_record(record)) {
        members.push_back(std::move(*member));
      }
      continue;
    }

    if (!reader.skip(wire_type)) {
      return members;
    }
  }
  return members;
}

std::string first_present(std::initializer_list<std::string_view> values) {
  for (const auto value : values) {
    if (!value.empty()) {
      return std::string(value);
    }
  }
  return {};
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

std::string quote_literal(std::string_view value) {
  std::string output = "'";
  for (const char character : value) {
    if (character == '\'') {
      output += "''";
    }
    else {
      output.push_back(character);
    }
  }
  output += '\'';
  return output;
}

std::int64_t local_epoch_day(std::int64_t seconds) {
  const auto time = static_cast<std::time_t>(seconds);
  std::tm local{};
#ifdef _WIN32
  localtime_s(&local, &time);
#else
  localtime_r(&time, &local);
#endif
  const int original_year = local.tm_year + 1900;
  const int month = local.tm_mon + 1;
  const int day = local.tm_mday;
  const int year = original_year - (month <= 2 ? 1 : 0);
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned year_of_era = static_cast<unsigned>(year - era * 400);
  const unsigned day_of_year =
    (153u * static_cast<unsigned>(month + (month > 2 ? -3 : 9)) + 2u) / 5u +
    static_cast<unsigned>(day) - 1u;
  const unsigned day_of_era =
    year_of_era * 365u + year_of_era / 4u - year_of_era / 100u + day_of_year;
  return static_cast<std::int64_t>(era) * 146097 + static_cast<std::int64_t>(day_of_era) -
         719468;
}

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

struct message_table_columns {
  std::optional<std::string> local_id;
  std::optional<std::string> server_id;
  std::optional<std::string> conversation_id;
  std::optional<std::string> sender_id;
  std::optional<std::string> is_outgoing;
  std::optional<std::string> create_time;
  std::optional<std::string> type;
  std::optional<std::string> subtype;
  std::optional<std::string> conversation;
  std::optional<std::string> sender;
  std::optional<std::string> content;
  std::optional<std::string> bytes_extra;
};

message_table_columns detect_message_table_columns(const std::set<std::string>& columns) {
  return {
    .local_id =
      first_column(columns, {"local_id", "localId", "LocalId", "msgId", "MsgId", "id", "Id"}),
    .server_id = first_column(columns,
      {"server_id", "msgSvrId", "MsgSvrId", "MsgSvrID", "serverId", "ServerId", "svrId", "SvrId"}),
    .conversation_id = first_column(
      columns, {"talkerId", "TalkerId", "chatId", "ChatId", "chat_id", "conversationId"}),
    .sender_id = first_column(columns,
      {"real_sender_id",
        "realSenderId",
        "RealSenderId",
        "senderId",
        "SenderId",
        "fromId",
        "FromId",
        "from_id"}),
    .is_outgoing = first_column(columns,
      {"isSend",
        "IsSend",
        "isSender",
        "IsSender",
        "is_send",
        "is_sent",
        "IsSent",
        "is_outgoing",
        "IsOutgoing"}),
    .create_time = first_column(columns,
      {"create_time", "createTime", "CreateTime", "timestamp", "Timestamp", "time", "Time"}),
    .type = first_column(
      columns, {"local_type", "type", "Type", "localType", "LocalType", "msgType", "MsgType"}),
    .subtype = first_column(
      columns, {"subType", "SubType", "subtype", "appMsgType", "AppMsgType", "appmsgType"}),
    .conversation =
      first_column(columns, {"strTalker", "StrTalker", "talker", "Talker", "userName", "UserName"}),
    .sender = first_column(columns,
      {"strSender",
        "StrSender",
        "sender",
        "Sender",
        "sender_username",
        "senderUserName",
        "SenderUserName",
        "real_sender",
        "realSender",
        "real_sender_username",
        "fromUser",
        "FromUser",
        "fromUserName",
        "FromUserName"}),
    .content = first_column(columns,
      {"message_content",
        "strContent",
        "StrContent",
        "content",
        "Content",
        "msgContent",
        "MsgContent",
        "message"}),
    .bytes_extra = first_column(
      columns, {"packed_info_data", "bytesExtra", "BytesExtra", "extra", "Extra", "msgExtra"}),
  };
}

struct selected_message_row {
  static constexpr std::size_t column_count = 12;
  static constexpr std::size_t local_id = 0;
  static constexpr std::size_t server_id = 1;
  static constexpr std::size_t conversation_id = 2;
  static constexpr std::size_t sender_id = 3;
  static constexpr std::size_t is_outgoing = 4;
  static constexpr std::size_t create_time = 5;
  static constexpr std::size_t type = 6;
  static constexpr std::size_t subtype = 7;
  static constexpr std::size_t conversation = 8;
  static constexpr std::size_t sender = 9;
  static constexpr std::size_t content_hex = 10;
  static constexpr std::size_t bytes_extra_hex = 11;
};

std::string int_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", 0)" : "0";
}

std::string text_expr(const std::optional<std::string>& column) {
  return column ? "coalesce(" + quote_identifier(*column) + ", '')" : "''";
}

std::string hex_expr(const std::optional<std::string>& column) {
  return column ? "hex(coalesce(" + quote_identifier(*column) + ", ''))" : "''";
}

std::vector<std::string> load_message_tables(const sqlite_database& sqlite) {
  std::vector<std::string> tables;
  const auto rows = sqlite.rows(
    "select name from sqlite_master where type='table' and name glob 'Msg_*' order by name;");
  for (const auto& parts : rows) {
    if (!parts.empty()) {
      tables.push_back(parts[0]);
    }
  }
  return tables;
}

std::map<std::int64_t, std::string> load_name_map(const sqlite_database& sqlite) {
  std::map<std::int64_t, std::string> names;
  const auto columns = load_columns(sqlite, "Name2Id");
  if (columns.empty()) {
    return names;
  }

  const auto name_col = first_column(columns,
    {"user_name", "UserName", "userName", "UsrName", "usrName", "username", "name", "Name"});
  if (!name_col) {
    return names;
  }

  const auto sql =
    std::format("select rowid, {} from {};", text_expr(name_col), quote_identifier("Name2Id"));
  for (const auto& parts : sqlite.rows(sql)) {
    if (parts.size() >= 2 && !parts[1].empty()) {
      names.emplace(parse_or<std::int64_t>(parts[0], 0), parts[1]);
    }
  }
  return names;
}

std::map<std::string, std::string> build_table_conversation_map(
  const std::map<std::int64_t, std::string>& names) {
  std::map<std::string, std::string> conversations;
  for (const auto& [_, user_name] : names) {
    if (!user_name.empty()) {
      conversations.emplace("Msg_" + wechat_md5_hex(user_name), user_name);
    }
  }
  return conversations;
}

std::string resolve_table_conversation(
  const std::map<std::string, std::string>& conversations, std::string_view table) {
  const auto iter = conversations.find(std::string(table));
  return iter == conversations.end() ? std::string{} : iter->second;
}

std::string resolve_name(
  const std::map<std::int64_t, std::string>& names, std::int64_t id, std::string direct_value) {
  if (!direct_value.empty()) {
    return direct_value;
  }

  const auto iter = names.find(id);
  return iter == names.end() ? std::string{} : iter->second;
}

bool is_likely_text_content(std::string_view text) {
  if (text.empty()) {
    return false;
  }

  std::size_t control_count = 0;
  for (const unsigned char value : text) {
    if (value == '\n' || value == '\r' || value == '\t') {
      continue;
    }
    if (value < 0x20) {
      ++control_count;
    }
  }
  return control_count == 0;
}

bool is_valid_utf8(std::string_view text) {
  const auto continuation = [](unsigned char value) { return (value & 0xc0) == 0x80; };

  for (std::size_t index = 0; index < text.size();) {
    const auto first = static_cast<unsigned char>(text[index]);
    if (first <= 0x7f) {
      ++index;
      continue;
    }

    std::size_t width = 0;
    char32_t codepoint = 0;
    if (first >= 0xc2 && first <= 0xdf) {
      width = 2;
      codepoint = first & 0x1f;
    }
    else if (first >= 0xe0 && first <= 0xef) {
      width = 3;
      codepoint = first & 0x0f;
    }
    else if (first >= 0xf0 && first <= 0xf4) {
      width = 4;
      codepoint = first & 0x07;
    }
    else {
      return false;
    }

    if (index + width > text.size()) {
      return false;
    }

    for (std::size_t offset = 1; offset < width; ++offset) {
      const auto next = static_cast<unsigned char>(text[index + offset]);
      if (!continuation(next)) {
        return false;
      }
      codepoint = (codepoint << 6) | (next & 0x3f);
    }

    if ((width == 3 && codepoint < 0x800) || (width == 4 && codepoint < 0x10000) ||
        codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) {
      return false;
    }

    index += width;
  }
  return true;
}

bool is_exportable_text_content(std::string_view text) {
  return is_likely_text_content(text) && is_valid_utf8(text);
}

std::string decode_message_content(std::string_view raw_hex) {
  const auto content_bytes = hex_bytes(raw_hex);
  if (!content_bytes) {
    return {};
  }

  if (const auto decompressed =
        decompress_zstd_message_content(std::span<const std::byte>(*content_bytes))) {
    return is_exportable_text_content(*decompressed) ? *decompressed : std::string{};
  }

  auto text = hex_text(raw_hex);
  return is_exportable_text_content(text) ? text : std::string{};
}

std::string avatar_extension(std::span<const std::byte> bytes) {
  const auto byte_at = [&](std::size_t index) {
    return index < bytes.size() ? std::to_integer<unsigned char>(bytes[index]) : 0;
  };

  if (bytes.size() >= 3 && byte_at(0) == 0xff && byte_at(1) == 0xd8 && byte_at(2) == 0xff) {
    return ".jpg";
  }
  if (bytes.size() >= 8 && byte_at(0) == 0x89 && byte_at(1) == 0x50 && byte_at(2) == 0x4e &&
      byte_at(3) == 0x47) {
    return ".png";
  }
  if (bytes.size() >= 6 && byte_at(0) == 0x47 && byte_at(1) == 0x49 && byte_at(2) == 0x46) {
    return ".gif";
  }
  if (bytes.size() >= 12 && byte_at(0) == 0x52 && byte_at(1) == 0x49 && byte_at(2) == 0x46 &&
      byte_at(8) == 0x57 && byte_at(9) == 0x45 && byte_at(10) == 0x42 && byte_at(11) == 0x50) {
    return ".webp";
  }
  if (bytes.size() >= 2 && byte_at(0) == 0x42 && byte_at(1) == 0x4d) {
    return ".bmp";
  }
  return ".bin";
}

std::filesystem::path write_avatar_file(
  const std::filesystem::path& output_dir, std::string_view md5, std::span<const std::byte> bytes) {
  if (md5.empty() || bytes.empty()) {
    return {};
  }

  std::filesystem::create_directories(output_dir);
  const auto path = output_dir / (std::string(md5) + avatar_extension(bytes));
  if (std::filesystem::is_regular_file(path) && std::filesystem::file_size(path) == bytes.size()) {
    return path;
  }

  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write avatar image");
  }
  output.write(
    reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (!output) {
    throw std::runtime_error("failed to write avatar image");
  }
  return path;
}

class contact_index {
public:
  static contact_index load(const std::filesystem::path& db_path) {
    contact_index index;
    const sqlite_database sqlite(db_path);
    index.load_contacts(sqlite);
    index.load_chat_rooms(sqlite);
    index.load_members(sqlite);
    index.load_room_member_profiles(sqlite);
    return index;
  }

  chat_message_enrichment enrich(const chat_message& message) const {
    chat_message_enrichment enrichment{};
    if (const auto* value = contact_by_username(message.conversation)) {
      enrichment.conversation_contact = *value;
    }
    if (const auto* value = room_by_username(message.conversation)) {
      enrichment.room = *value;
    }
    if (const auto* value = contact_by_username(message.sender)) {
      enrichment.sender = *value;
    }
    if (message.is_group && !message.conversation.empty() && !message.sender.empty()) {
      enrichment.sender_is_room_member = is_room_member(message.conversation, message.sender);
      if (const auto* value = room_member_by_username(message.conversation, message.sender)) {
        enrichment.room_member = *value;
      }
    }
    return enrichment;
  }

  void visit_contact_names(
    const std::function<bool(const std::string&, chat_contact_name_source)>& visitor) const {
    for (const auto& [username, profile] : contact_by_username_) {
      if (is_chat_room_username(username) || username.starts_with("gh_") || username == "filehelper") continue;
      if (!profile.nickname.empty() &&
          !visitor(profile.nickname, chat_contact_name_source::nickname)) return;
      if (!profile.remark.empty() && profile.remark != profile.nickname &&
          !visitor(profile.remark, chat_contact_name_source::remark)) return;
    }
  }

  void export_room_members(
    const chat_room_member_export_options& options, const chat_room_member_handler& handler) const {
    for (const auto& [room_username, room] : room_by_username_) {
      if (!matches_room(room, options)) {
        continue;
      }

      for (const auto& member_username : room_member_usernames(room_username)) {
        chat_room_member member{};
        member.room = room;
        if (const auto* contact = contact_by_username(member_username)) {
          member.contact = *contact;
        }
        else {
          member.contact.username = member_username;
          member.contact.display_name = member_username;
        }
        if (const auto* profile = room_member_by_username(room_username, member_username)) {
          member.room_display_name = profile->room_display_name;
        }
        handler(std::move(member));
      }
    }
  }

private:
  static bool matches_room(
    const chat_room_profile& room, const chat_room_member_export_options& options) {
    if (options.room_username && room.username != *options.room_username) {
      return false;
    }
    if (options.room_display_name && room.display_name != *options.room_display_name) {
      return false;
    }
    return true;
  }

  const chat_contact_profile* contact_by_username(std::string_view username) const {
    const auto iter = contact_by_username_.find(std::string(username));
    return iter == contact_by_username_.end() ? nullptr : &iter->second;
  }

  const chat_room_profile* room_by_username(std::string_view username) const {
    const auto iter = room_by_username_.find(std::string(username));
    return iter == room_by_username_.end() ? nullptr : &iter->second;
  }

  bool is_room_member(std::string_view room_username, std::string_view member_username) const {
    const auto room_iter = member_usernames_by_room_.find(std::string(room_username));
    if (room_iter == member_usernames_by_room_.end()) {
      return false;
    }
    const auto& members = room_iter->second;
    return members.find(std::string(member_username)) != members.end();
  }

  const chat_room_member_profile* room_member_by_username(
    std::string_view room_username, std::string_view member_username) const {
    const auto room_iter = member_profiles_by_room_.find(std::string(room_username));
    if (room_iter == member_profiles_by_room_.end()) {
      return nullptr;
    }
    const auto member_iter = room_iter->second.find(std::string(member_username));
    return member_iter == room_iter->second.end() ? nullptr : &member_iter->second;
  }

  std::set<std::string> room_member_usernames(std::string_view room_username) const {
    std::set<std::string> members;
    if (const auto iter = member_usernames_by_room_.find(std::string(room_username));
        iter != member_usernames_by_room_.end()) {
      members.insert(iter->second.begin(), iter->second.end());
    }
    if (const auto iter = member_profiles_by_room_.find(std::string(room_username));
        iter != member_profiles_by_room_.end()) {
      for (const auto& member : iter->second) {
        members.insert(member.first);
      }
    }
    return members;
  }

  void load_contacts(const sqlite_database& sqlite) {
    const auto columns = load_columns(sqlite, "contact");
    if (columns.empty()) {
      return;
    }

    const auto sql = std::format("select {}, {}, {}, {}, {}, {}, {}, {}, {}, {} from {};",
      int_expr(first_column(columns, {"id", "Id"})),
      text_expr(first_column(columns, {"username", "userName", "UserName"})),
      text_expr(first_column(columns, {"nick_name", "nickname", "nickName", "NickName"})),
      text_expr(first_column(columns, {"remark", "Remark"})),
      text_expr(first_column(columns, {"alias", "Alias"})),
      text_expr(first_column(columns, {"province", "Province", "province_name"})),
      text_expr(first_column(columns, {"city", "City", "city_name"})),
      text_expr(first_column(columns, {"big_head_url", "bigHeadUrl", "BigHeadUrl"})),
      text_expr(first_column(columns, {"small_head_url", "smallHeadUrl", "SmallHeadUrl"})),
      hex_expr(first_column(columns, {"extra_buffer", "extraBuffer", "ExtraBuffer"})),
      quote_identifier("contact"));
    for (const auto& parts : sqlite.rows(sql)) {
      if (parts.size() < 10 || parts[1].empty()) {
        continue;
      }

      chat_contact_profile contact{};
      contact.id = parse_or<std::int64_t>(parts[0], 0);
      contact.username = parts[1];
      contact.nickname = parts[2];
      contact.remark = parts[3];
      contact.alias = parts[4];
      contact.province = parts[5];
      contact.city = parts[6];
      contact.big_head_url = parts[7];
      contact.small_head_url = parts[8];
      const auto extra = parse_contact_extra_buffer(parts[9]);
      if (contact.province.empty()) {
        contact.province = extra.province;
      }
      if (contact.city.empty()) {
        contact.city = extra.city;
      }
      contact.display_name =
        first_present({contact.remark, contact.nickname, contact.alias, contact.username});
      contact_by_id_.emplace(contact.id, contact.username);
      contact_by_username_.emplace(contact.username, std::move(contact));
    }
  }

  void load_chat_rooms(const sqlite_database& sqlite) {
    const auto sql =
      "select cr.id, coalesce(cr.username,''), coalesce(c.nick_name,''), coalesce(c.remark,''), "
      "coalesce(cr.owner,''), count(cm.member_id) "
      "from chat_room cr "
      "left join contact c on c.id = cr.id "
      "left join chatroom_member cm on cm.room_id = cr.id "
      "group by cr.id, cr.username, c.nick_name, c.remark, cr.owner;";
    for (const auto& parts : sqlite.rows(sql)) {
      if (parts.size() < 6 || parts[1].empty()) {
        continue;
      }

      chat_room_profile room{};
      room.username = parts[1];
      room.display_name = first_present({parts[3], parts[2], parts[1]});
      room.owner = parts[4];
      room.member_count = parse_or<std::size_t>(parts[5], std::size_t{0});
      room_username_by_id_.emplace(parse_or<std::int64_t>(parts[0], 0), room.username);
      room_by_username_.emplace(room.username, std::move(room));
    }
  }

  void load_members(const sqlite_database& sqlite) {
    for (const auto& parts : sqlite.rows("select room_id, member_id from chatroom_member;")) {
      if (parts.size() < 2) {
        continue;
      }
      const auto room_iter = room_username_by_id_.find(parse_or<std::int64_t>(parts[0], 0));
      const auto member_iter = contact_by_id_.find(parse_or<std::int64_t>(parts[1], 0));
      if (room_iter != room_username_by_id_.end() && member_iter != contact_by_id_.end()) {
        member_usernames_by_room_[room_iter->second].insert(member_iter->second);
      }
    }
  }

  void load_room_member_profiles(const sqlite_database& sqlite) {
    const auto sql = "select coalesce(username,''), hex(coalesce(ext_buffer,'')) from chat_room;";
    for (const auto& parts : sqlite.rows(sql)) {
      if (parts.size() < 2 || parts[0].empty() || parts[1].empty()) {
        continue;
      }

      auto& members = member_profiles_by_room_[parts[0]];
      for (auto& member : parse_room_members_ext_buffer(parts[1])) {
        if (!member.username.empty()) {
          members.emplace(member.username, std::move(member));
        }
      }
    }
  }

  std::map<std::int64_t, std::string> contact_by_id_;
  std::map<std::int64_t, std::string> room_username_by_id_;
  std::map<std::string, chat_contact_profile> contact_by_username_;
  std::map<std::string, chat_room_profile> room_by_username_;
  std::map<std::string, std::set<std::string>> member_usernames_by_room_;
  std::map<std::string, std::map<std::string, chat_room_member_profile>> member_profiles_by_room_;
};

class avatar_index {
public:
  static avatar_index load(
    const std::filesystem::path& db_path, const std::filesystem::path& output_dir) {
    avatar_index index;
    const sqlite_database sqlite(db_path);
    index.load_avatars(sqlite, output_dir);
    return index;
  }

  const chat_avatar_profile* avatar_by_username(std::string_view username) const {
    const auto iter = avatar_by_username_.find(std::string(username));
    return iter == avatar_by_username_.end() ? nullptr : &iter->second;
  }

private:
  void load_avatars(const sqlite_database& sqlite, const std::filesystem::path& output_dir) {
    const auto sql =
      "select coalesce(username,''), coalesce(md5,''), hex(coalesce(image_buffer,'')), "
      "coalesce(update_time,0) from head_image;";
    for (const auto& parts : sqlite.rows(sql)) {
      if (parts.size() < 4 || parts[0].empty() || parts[1].empty() || parts[2].empty()) {
        continue;
      }

      const auto bytes = hex_bytes(parts[2]);
      if (!bytes || bytes->empty()) {
        continue;
      }

      chat_avatar_profile avatar{};
      avatar.username = parts[0];
      avatar.md5 = parts[1];
      avatar.byte_size = bytes->size();
      avatar.update_time = parse_or<std::int64_t>(parts[3], 0);
      avatar.path = write_avatar_file(output_dir, avatar.md5, std::span<const std::byte>(*bytes));
      avatar_by_username_[avatar.username] = std::move(avatar);
    }
  }

  std::map<std::string, chat_avatar_profile> avatar_by_username_;
};

std::int64_t history_time_ms(std::int64_t timestamp) {
  if (timestamp <= 0) return 0;
  return timestamp <= 100000000000LL ? timestamp * 1000 : timestamp;
}

enum class message_projection { full, activity, activity_with_text, group_content };

template<typename Handler>
void load_messages_from_table(const sqlite_database& sqlite,
  const std::filesystem::path& db_path,
  const std::map<std::int64_t, std::string>& names,
  const std::map<std::string, std::string>& table_conversations,
  std::string_view table,
  std::string_view self_username,
  int limit,
  Handler&& handler,
  std::string_view row_ids = {},
  message_projection projection = message_projection::full) {
  const auto columns = load_columns(sqlite, table);
  if (columns.empty()) {
    return;
  }

  const auto table_columns = detect_message_table_columns(columns);
  const auto order_expr = table_columns.create_time
                            ? quote_identifier(*table_columns.create_time) + " desc"
                            : "rowid desc";
  const bool full = projection == message_projection::full;
  auto content = hex_expr(table_columns.content);
  auto type = int_expr(table_columns.type);
  auto subtype = int_expr(table_columns.subtype);
  if (!row_ids.empty()) {
    // A migration can leave a mix of explicit and packed subtypes in one table.
    subtype = std::format("coalesce(nullif(cast({} as integer), 0), ({} >> 32))", subtype, type);
    type = "(" + type + " & 4294967295)";
  }
  if (!full) {
    const auto kinds = projection == message_projection::group_content ? "1,47,49"
                       : projection == message_projection::activity_with_text ? "1,49" : "49";
    content = std::format("case when {} in ({}) then {} else '' end", type, kinds, content);
  }
  const auto sql = std::format(
    "select {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {} from {} {};",
    int_expr(table_columns.local_id),
    int_expr(table_columns.server_id),
    int_expr(table_columns.conversation_id),
    int_expr(table_columns.sender_id),
    text_expr(table_columns.is_outgoing),
    int_expr(table_columns.create_time),
    type,
    subtype,
    text_expr(table_columns.conversation),
    text_expr(table_columns.sender),
    content,
    full ? hex_expr(table_columns.bytes_extra) : "''",
    row_ids.empty() ? "0" : "rowid",
    quote_identifier(table),
    row_ids.empty() ? std::format("order by {} limit {}", order_expr, limit)
                    : std::format("where rowid in ({})", row_ids));

  sqlite.for_each_row(sql, [&](const std::vector<std::string>& parts) {
    if (parts.size() < selected_message_row::column_count) {
      return;
    }

    chat_message_row row{};
    row.source_database = db_path.filename().string();
    row.source_table = std::string(table);
    row.local_id = parse_or<std::int64_t>(parts[selected_message_row::local_id], 0);
    row.server_id = parse_or<std::int64_t>(parts[selected_message_row::server_id], 0);
    row.conversation_id =
      parse_or<std::int64_t>(parts[selected_message_row::conversation_id], 0);
    row.sender_id = parse_or<std::int64_t>(parts[selected_message_row::sender_id], 0);
    const auto& direction = parts[selected_message_row::is_outgoing];
    row.is_outgoing = parse_or<int>(direction, 0) != 0;
    row.create_time = parse_or<std::int64_t>(parts[selected_message_row::create_time], 0);
    row.local_type = parse_or<int>(parts[selected_message_row::type], 0);
    row.subtype = parse_or<int>(parts[selected_message_row::subtype], 0);
    row.conversation =
      resolve_name(names, row.conversation_id, parts[selected_message_row::conversation]);
    if (row.conversation.empty()) {
      row.conversation = resolve_table_conversation(table_conversations, table);
    }
    row.sender = resolve_name(names, row.sender_id, parts[selected_message_row::sender]);
    if (!self_username.empty() && row.sender == self_username) {
      row.is_outgoing = true;
    }
    row.raw_content_hex = parts[selected_message_row::content_hex];
    row.content = decode_message_content(row.raw_content_hex);
    row.bytes_extra_hex = parts[selected_message_row::bytes_extra_hex];
    auto message = normalize_chat_message(row);
    message.create_time_ms = history_time_ms(row.create_time);
    message.direction_known = direction == "0" || direction == "1" ||
      (!self_username.empty() && (row.sender == self_username ||
        (message.is_group && !row.sender.empty() && !is_chat_room_username(row.sender)))) ||
      (!message.is_group && !row.sender.empty() && row.sender == row.conversation);
    handler(std::move(message), parse_or<std::int64_t>(parts.back(), 0));
  });
}

chat_message_enrichment enrich_message(const chat_message& message,
  std::string_view self_username,
  const contact_index* contacts,
  const avatar_index* avatars) {
  auto enrichment = contacts ? contacts->enrich(message) : chat_message_enrichment{};
  if (avatars) {
    if (const auto* value = avatars->avatar_by_username(message.conversation)) {
      enrichment.conversation_avatar = *value;
    }
    const std::string_view sender =
      message.is_outgoing && !self_username.empty() ? self_username : std::string_view(message.sender);
    if (const auto* value = avatars->avatar_by_username(sender)) {
      enrichment.sender_avatar = *value;
    }
  }
  return enrichment;
}

class chat_message_export_session {
public:
  explicit chat_message_export_session(const message_export_options& options)
    : options_(options),
      limit_per_table_(options.limit_per_table > 0 ? options.limit_per_table : 100),
      sqlite_(options.message_db_path),
      contacts_(options.contacts_db_path.empty()
                  ? std::optional<contact_index>{}
                  : std::make_optional(contact_index::load(options.contacts_db_path))),
      avatar_output_dir_(options.avatar_output_dir.empty()
                           ? std::filesystem::path(options.head_images_db_path.string() + ".avatars")
                           : options.avatar_output_dir),
      avatars_(options.head_images_db_path.empty()
                 ? std::optional<avatar_index>{}
                 : std::make_optional(
                     avatar_index::load(options.head_images_db_path, avatar_output_dir_))),
      names_(load_name_map(sqlite_)),
      table_conversations_(build_table_conversation_map(names_)),
      tables_(load_message_tables(sqlite_)) {}

  void export_to(const exported_chat_message_handler& handler) const {
    for (const auto& table : tables_) {
      load_messages_from_table(sqlite_,
        options_.message_db_path,
        names_,
        table_conversations_,
        table,
        options_.self_username,
        limit_per_table_,
        [&](chat_message message, std::int64_t) {
          if (options_.group_only && !message.is_group) {
            return;
          }
          handler({message,
            enrich_message(message,
              options_.self_username,
              contacts_ ? &*contacts_ : nullptr,
              avatars_ ? &*avatars_ : nullptr)});
        });
    }
  }

private:
  message_export_options options_;
  int limit_per_table_;
  sqlite_database sqlite_;
  std::optional<contact_index> contacts_;
  std::filesystem::path avatar_output_dir_;
  std::optional<avatar_index> avatars_;
  std::map<std::int64_t, std::string> names_;
  std::map<std::string, std::string> table_conversations_;
  std::vector<std::string> tables_;
};

} // namespace

struct chat_history::index {
  struct shard {
    std::filesystem::path path;
    std::map<std::int64_t, std::string> names;
    std::map<std::string, std::string> conversations;
  };
  struct source {
    std::size_t shard_id;
    std::string table;
  };
  struct location {
    std::int64_t time_ms;
    std::int64_t row_id;
    std::size_t source_id;
    std::int64_t server_id;
    std::int64_t local_id;
    int local_type;
  };

  std::string self;
  std::optional<contact_index> contacts;
  std::optional<avatar_index> avatars;
  std::vector<shard> shards;
  std::vector<source> sources;
  std::map<std::string, std::vector<location>> threads;

  index(const std::vector<std::filesystem::path>& paths, const message_export_options& options)
    : self(options.self_username) {
    if (!options.contacts_db_path.empty()) {
      contacts = contact_index::load(options.contacts_db_path);
    }
    if (!options.head_images_db_path.empty()) {
      const auto dir = options.avatar_output_dir.empty()
                         ? std::filesystem::path(options.head_images_db_path.string() + ".avatars")
                         : options.avatar_output_dir;
      avatars = avatar_index::load(options.head_images_db_path, dir);
    }

    // Only a positive server ID identifies an overlap between shards. Local IDs
    // and timestamps can legitimately repeat, even within the same conversation.
    std::map<std::string, std::unordered_map<std::int64_t, std::size_t>> seen;
    std::set<std::filesystem::path> opened;
    for (const auto& path : paths) {
      if (!opened.insert(path).second) {
        continue;
      }
      const sqlite_database sqlite(path);
      const auto shard_id = shards.size();
      auto& db = shards.emplace_back();
      db.path = path;
      db.names = load_name_map(sqlite);
      db.conversations = build_table_conversation_map(db.names);
      for (const auto& table : load_message_tables(sqlite)) {
        const auto columns = detect_message_table_columns(load_columns(sqlite, table));
        const auto fallback = resolve_table_conversation(db.conversations, table);
        const auto source_id = sources.size();
        sources.push_back({shard_id, table});
        const auto sql = std::format("select rowid, {}, {}, {}, {}, {}, ({} & 4294967295) from {};",
          int_expr(columns.create_time), int_expr(columns.server_id), int_expr(columns.conversation_id),
          text_expr(columns.conversation), int_expr(columns.local_id), int_expr(columns.type), quote_identifier(table));
        sqlite.for_each_row(sql, [&](const std::vector<std::string>& row) {
          auto name = resolve_name(db.names, parse_or<std::int64_t>(row[3], 0), row[4]);
          if (name.empty()) {
            name = fallback;
          }
          if (name.empty() || (options.group_only && !is_chat_room_username(name))) {
            return;
          }
          const auto server_id = parse_or<std::int64_t>(row[2], 0);
          if (paths.size() > 1 && server_id > 0) {
            const auto [it, inserted] = seen[name].try_emplace(server_id, shard_id);
            if (!inserted && it->second != shard_id) {
              return;
            }
          }
          const auto time = history_time_ms(parse_or<std::int64_t>(row[1], 0));
          threads[name].push_back({time, parse_or<std::int64_t>(row[0], 0), source_id,
            server_id, parse_or<std::int64_t>(row[5], 0), parse_or<int>(row[6], 0)});
        });
      }
    }
    for (auto& [name, rows] : threads) {
      std::sort(rows.begin(), rows.end(), [](const location& a, const location& b) {
        return std::tie(a.time_ms, a.source_id, a.row_id) < std::tie(b.time_ms, b.source_id, b.row_id);
      });
    }
  }

  // Batch by table, restoring chronological positions independently of SQLite's IN order.
  std::vector<exported_chat_message> read(std::span<const location> rows,
    message_projection projection = message_projection::full) const {
    std::map<std::size_t, std::map<std::int64_t, std::size_t>> batches;
    std::vector<std::pair<std::size_t, std::size_t>> repeats;
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto [it, inserted] = batches[rows[i].source_id].emplace(rows[i].row_id, i);
      if (!inserted) repeats.emplace_back(i, it->second);
    }
    std::vector<exported_chat_message> result(rows.size());
    std::optional<sqlite_database> sqlite;
    std::size_t current = shards.size();
    std::size_t loaded = 0;
    for (const auto& [source_id, positions] : batches) {
      const auto& src = sources[source_id];
      const auto& db = shards[src.shard_id];
      if (current != src.shard_id) {
        current = src.shard_id;
        sqlite.emplace(db.path);
      }
      std::string ids;
      for (const auto& [id, position] : positions) {
        if (!ids.empty()) {
          ids += ',';
        }
        ids += std::to_string(id);
      }
      load_messages_from_table(*sqlite, db.path, db.names, db.conversations, src.table, self, 0,
        [&](chat_message message, std::int64_t row_id) {
          const auto i = positions.at(row_id);
          // Never attach an old snapshot timestamp to a replacement row.
          const auto& expected = rows[i];
          if (message.create_time_ms != expected.time_ms || message.server_id != expected.server_id ||
              message.local_id != expected.local_id) {
            throw std::runtime_error("Message history changed; refresh messages");
          }
          message.create_time = message.create_time_ms / 1000;
          if (projection == message_projection::full) {
            result[i].enrichment = enrich_message(message, self,
              contacts ? &*contacts : nullptr, avatars ? &*avatars : nullptr);
          }
          result[i].message = std::move(message);
          ++loaded;
        }, ids, projection);
    }
    if (loaded + repeats.size() != rows.size()) {
      throw std::runtime_error("Message history changed; refresh messages");
    }
    for (const auto& [target, original] : repeats) result[target] = result[original];
    return result;
  }
};

chat_history::chat_history(const std::vector<std::filesystem::path>& paths,
  const message_export_options& options) : index_(std::make_shared<index>(paths, options)) {}

void chat_history::visit_timeline(const std::string& conversation,
  const std::function<bool(std::int64_t, int)>& visitor) const {
  const auto it = index_->threads.find(conversation);
  if (it == index_->threads.end()) return;
  for (const auto& row : it->second) {
    if (!visitor(row.time_ms, row.local_type)) break;
  }
}

const std::string& chat_history::self_username() const { return index_->self; }

std::optional<chat_contact_profile> chat_history::contact(const std::string& username) const {
  if (!index_->contacts) return std::nullopt;
  chat_message message{};
  message.conversation = username;
  return index_->contacts->enrich(message).conversation_contact;
}

void chat_history::visit_contact_names(
  const std::function<bool(const std::string&, chat_contact_name_source)>& visitor) const {
  if (index_->contacts) index_->contacts->visit_contact_names(visitor);
}

std::vector<chat_room_member> chat_history::room_members(const std::string& conversation) const {
  std::vector<chat_room_member> members;
  if (index_->contacts) {
    chat_room_member_export_options options;
    options.room_username = conversation;
    index_->contacts->export_room_members(options,
      [&](chat_room_member member) { members.push_back(std::move(member)); });
  }
  return members;
}

std::vector<chat_conversation_summary> chat_history::conversations() const {
  std::vector<index::location> latest;
  for (const auto& [name, rows] : index_->threads) {
    latest.push_back(rows.back());
  }
  std::stable_sort(latest.begin(), latest.end(), [](const auto& a, const auto& b) {
    return a.time_ms > b.time_ms;
  });
  std::vector<chat_conversation_summary> result;
  for (auto& entry : index_->read(latest)) {
    const auto count = index_->threads.at(entry.message.conversation).size();
    result.push_back({std::move(entry), count});
  }
  return result;
}

std::vector<exported_chat_message> chat_history::page(
  const std::string& conversation, std::size_t offset, std::size_t limit) const {
  const auto it = index_->threads.find(conversation);
  if (it == index_->threads.end() || offset >= it->second.size()) {
    return {};
  }
  const auto end = it->second.size() - offset;
  const auto count = std::min(end, limit);
  auto entries = index_->read(std::span(it->second).subspan(end - count, count));
  for (const auto& entry : entries) {
    if (entry.message.conversation != conversation) {
      throw std::runtime_error("Message history changed; refresh messages");
    }
  }
  return entries;
}

void chat_history::visit_activity(const std::string& conversation, bool include_text,
  const std::function<bool(std::size_t, const chat_message&)>& visitor,
  std::int64_t from_ms, std::optional<std::int64_t> until_ms) const {
  const auto it = index_->threads.find(conversation);
  if (it == index_->threads.end()) {
    return;
  }
  const auto projection = !include_text ? message_projection::activity
                        : is_chat_room_username(conversation) ? message_projection::group_content
                                                             : message_projection::activity_with_text;
  const auto& all = it->second;
  const auto before = [](const index::location& row, std::int64_t time) { return row.time_ms < time; };
  const auto first = std::lower_bound(all.begin(), all.end(), from_ms, before);
  const auto last = until_ms ? std::lower_bound(first, all.end(), *until_ms, before) : all.end();
  auto rows = std::span(first, last);
  auto position = static_cast<std::size_t>(first - all.begin());
  while (!rows.empty()) {
    const auto count = std::min<std::size_t>(rows.size(), 256);
    for (const auto& entry : index_->read(rows.first(count), projection)) {
      if (entry.message.conversation != conversation) {
        throw std::runtime_error("Message history changed; refresh messages");
      }
      if (!visitor(position++, entry.message)) {
        return;
      }
    }
    rows = rows.subspan(count);
  }
}

std::vector<exported_chat_message> chat_history::messages_at(
  const std::string& conversation, const std::vector<std::size_t>& positions) const {
  const auto& rows = index_->threads.at(conversation);
  std::vector<index::location> selected;
  for (const auto pos : positions) {
    selected.push_back(rows.at(pos));
  }
  auto entries = index_->read(selected);
  for (const auto& entry : entries) {
    if (entry.message.conversation != conversation) {
      throw std::runtime_error("Message history changed; refresh messages");
    }
  }
  return entries;
}

std::vector<chat_daily_message_count> chat_history::daily_counts(
  const std::string& conversation, std::int64_t from_time, std::int64_t to_time) const {
  const auto it = index_->threads.find(conversation);
  if (it == index_->threads.end()) {
    return {};
  }
  std::map<std::int64_t, std::size_t> counts;
  for (const auto& row : it->second) {
    const auto seconds = row.time_ms / 1000;
    if (seconds > 0 && seconds >= from_time && seconds < to_time) {
      ++counts[local_epoch_day(seconds)];
    }
  }
  std::vector<chat_daily_message_count> result;
  for (const auto& [day, count] : counts) {
    result.push_back({day, count});
  }
  return result;
}

void export_chat_messages(
  const message_export_options& options, const exported_chat_message_handler& handler) {
  chat_message_export_session(options).export_to(handler);
}

std::vector<exported_chat_message> export_chat_messages(const message_export_options& options) {
  std::vector<exported_chat_message> exported;
  export_chat_messages(
    options, [&](exported_chat_message message) { exported.push_back(std::move(message)); });
  return exported;
}

std::vector<chat_daily_message_count> summarize_chat_message_daily_counts(
  const chat_frequency_options& options) {
  if (options.message_db_path.empty() || options.conversation.empty()) {
    return {};
  }

  const sqlite_database sqlite(options.message_db_path);
  const auto names = load_name_map(sqlite);
  const auto table_conversations = build_table_conversation_map(names);
  const auto tables = load_message_tables(sqlite);
  const auto target_table = "Msg_" + wechat_md5_hex(options.conversation);

  std::set<std::int64_t> conversation_ids;
  for (const auto& [id, name] : names) {
    if (name == options.conversation) {
      conversation_ids.insert(id);
    }
  }

  std::map<std::int64_t, std::size_t> daily_counts;
  const auto accumulate = [&](const std::string& sql) {
    sqlite.for_each_row(sql, [&](const std::vector<std::string>& parts) {
      if (parts.empty()) {
        return;
      }
      auto create_time = parse_or<std::int64_t>(parts[0], 0);
      if (create_time <= 0) {
        return;
      }
      if (create_time > 100000000000LL) {
        create_time /= 1000;
      }
      if (options.from_time > 0 && create_time < options.from_time) {
        return;
      }
      if (options.to_time > 0 && create_time >= options.to_time) {
        return;
      }
      ++daily_counts[local_epoch_day(create_time)];
    });
  };

  for (const auto& table : tables) {
    const auto columns = load_columns(sqlite, table);
    if (columns.empty()) {
      continue;
    }
    const auto table_columns = detect_message_table_columns(columns);
    if (!table_columns.create_time) {
      continue;
    }

    const auto select_time = "select " + quote_identifier(*table_columns.create_time) + " from " +
                             quote_identifier(table);
    if (table == target_table) {
      accumulate(select_time + ";");
      continue;
    }

    std::vector<std::string> conditions;
    if (table_columns.conversation) {
      conditions.push_back("(" + quote_identifier(*table_columns.conversation) + " = " +
                           quote_literal(options.conversation) + ")");
    }
    if (table_columns.conversation_id && !conversation_ids.empty()) {
      std::string id_list;
      for (const auto id : conversation_ids) {
        if (!id_list.empty()) {
          id_list += ", ";
        }
        id_list += std::to_string(id);
      }
      conditions.push_back("(" + quote_identifier(*table_columns.conversation_id) + " in (" +
                           id_list + "))");
    }

    if (conditions.empty()) {
      if (resolve_table_conversation(table_conversations, table) == options.conversation) {
        accumulate(select_time + ";");
      }
      continue;
    }

    std::string where;
    for (const auto& condition : conditions) {
      if (!where.empty()) {
        where += " or ";
      }
      where += condition;
    }
    accumulate(select_time + " where " + where + ";");
  }

  std::vector<chat_daily_message_count> counts;
  counts.reserve(daily_counts.size());
  for (const auto& [day, count] : daily_counts) {
    counts.push_back({.day = day, .count = count});
  }
  return counts;
}

void export_chat_room_members(
  const chat_room_member_export_options& options, const chat_room_member_handler& handler) {
  contact_index::load(options.contacts_db_path).export_room_members(options, handler);
}

std::vector<chat_room_member> export_chat_room_members(
  const chat_room_member_export_options& options) {
  std::vector<chat_room_member> members;
  export_chat_room_members(
    options, [&](chat_room_member member) { members.push_back(std::move(member)); });
  return members;
}

std::vector<chat_room_member_city_stat> summarize_chat_room_member_cities(
  const chat_room_member_city_stat_options& options) {
  std::map<std::pair<std::string, std::string>, std::size_t> counts;
  export_chat_room_members(options.members, [&](chat_room_member member) {
    if (!options.include_unknown_location && member.contact.province.empty() &&
        member.contact.city.empty()) {
      return;
    }
    ++counts[{member.contact.province, member.contact.city}];
  });

  std::vector<chat_room_member_city_stat> stats;
  stats.reserve(counts.size());
  for (const auto& [location, count] : counts) {
    stats.push_back({
      .province = location.first,
      .city = location.second,
      .member_count = count,
    });
  }
  std::sort(stats.begin(), stats.end(), [](const auto& left, const auto& right) {
    if (left.member_count != right.member_count) {
      return left.member_count > right.member_count;
    }
    if (left.province != right.province) {
      return left.province < right.province;
    }
    return left.city < right.city;
  });
  return stats;
}

std::vector<chat_room_member_city_stat> summarize_chat_room_member_cities(
  const chat_room_member_export_options& options) {
  return summarize_chat_room_member_cities({
    .members = options,
  });
}

} // namespace ksana::core
