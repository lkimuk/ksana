#include "temp_directory.h"

#include <ksana/core/message_exporter.h>
#include <ksana/core/image_resource.h>

#include <sqlite3.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

class sqlite_fixture {
public:
  explicit sqlite_fixture(const std::filesystem::path& path) {
    sqlite3* handle = nullptr;
    if (sqlite3_open(path.string().c_str(), &handle) != SQLITE_OK) {
      const std::string message = handle != nullptr ? sqlite3_errmsg(handle) : "sqlite open failed";
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      throw std::runtime_error(message);
    }
    db_.reset(handle);
  }

  void exec(std::string_view sql) const {
    char* error = nullptr;
    if (sqlite3_exec(db_.get(), std::string(sql).c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
      std::string message = error != nullptr ? error : "sqlite exec failed";
      sqlite3_free(error);
      throw std::runtime_error(message);
    }
  }

private:
  struct database_deleter {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
  };

  std::unique_ptr<sqlite3, database_deleter> db_;
};

struct fixture_paths {
  ksana::test::temp_directory temp;
  std::filesystem::path root = temp.path();
  std::filesystem::path message_db = root / "message.db";
  std::filesystem::path contacts_db = root / "contacts.db";
  std::filesystem::path head_images_db = root / "head_images.db";
  std::filesystem::path avatars = root / "avatars";
};

std::string blob_hex(std::string_view text) {
  static constexpr char digits[] = "0123456789ABCDEF";
  std::string output;
  output.reserve(text.size() * 2);
  for (const unsigned char value : text) {
    output.push_back(digits[value >> 4]);
    output.push_back(digits[value & 0x0f]);
  }
  return output;
}

std::string sql_blob(std::string_view text) { return "x'" + blob_hex(text) + "'"; }

std::string reference_message_xml() {
  return "<msg><appmsg appid=\"\" sdkver=\"0\">"
         "<title>reply title</title>"
         "<type>57</type>"
         "<refermsg>"
         "<type>1</type>"
         "<svrid>777</svrid>"
         "<fromusr>bob</fromusr>"
         "<displayname>Bob</displayname>"
         "<content>quoted &amp; escaped</content>"
         "<createtime>1700000000</createtime>"
         "</refermsg>"
         "</appmsg></msg>";
}

std::string revoke_message_xml() {
  return "<sysmsg type=\"revokemsg\">"
         "<revokemsg>"
         "<session>room@chatroom</session>"
         "<msgid>888</msgid>"
         "<replacemsg>Alice recalled a message</replacemsg>"
         "</revokemsg>"
         "</sysmsg>";
}

std::string mini_program_message_xml() {
  return "<msg><appmsg appid=\"wx/mini\" sdkver=\"0\">"
         "<title>mini title</title>"
         "<des>mini description</des>"
         "<type>33</type>"
         "<url />"
         "<weappinfo>"
         "<username>gh_mini@app</username>"
         "<appid>wx123</appid>"
         "<pagepath>pages/index?x=1</pagepath>"
         "<appservicetype>1</appservicetype>"
         "</weappinfo>"
         "</appmsg></msg>";
}

std::string pat_message_xml() {
  return "<msg><appmsg appid=\"\" sdkver=\"0\">"
         "<title>Alice patted Bob</title>"
         "<type>62</type>"
         "<patinfo>"
         "<fromusername>alice</fromusername>"
         "<chatusername>room@chatroom</chatusername>"
         "<pattedusername>bob</pattedusername>"
         "<patsuffix>waves</patsuffix>"
         "<template>\"${alice}\" patted \"${bob}\"</template>"
         "</patinfo>"
         "</appmsg></msg>";
}

void create_message_db(const std::filesystem::path& path) {
  sqlite_fixture db(path);
  db.exec("create table Name2Id(user_name text);");
  db.exec("insert into Name2Id(rowid, user_name) values"
          "(1, 'room@chatroom'),"
          "(2, 'alice'),"
          "(3, 'self_user'),"
          "(4, 'bob');");
  db.exec("create table Msg_0("
          "local_id integer,"
          "msgSvrId integer,"
          "talkerId integer,"
          "real_sender_id integer,"
          "isSend integer,"
          "createTime integer,"
          "type integer,"
          "subType integer,"
          "strTalker text,"
          "strSender text,"
          "content blob,"
          "bytesExtra blob);");
  db.exec(std::string("insert into Msg_0 values"
                      "(10, 1000, 1, 2, 0, 300, 1, 0, '', '', ") +
          sql_blob("alice:\nhello group") +
          ", x''),"
          "(11, 1001, 2, 2, 0, 200, 1, 0, '', '', " +
          sql_blob("direct chat") +
          ", x''),"
          "(12, 1002, 1, 3, 0, 100, 1, 0, '', '', " +
          sql_blob("self_user:\noutgoing group") +
          ", x'0102'),"
          "(13, 1003, 1, 2, 0, 90, 49, 57, '', '', " +
          sql_blob(reference_message_xml()) +
          ", x''),"
          "(14, 1004, 1, 2, 0, 80, 10000, 0, '', '', " +
          sql_blob(revoke_message_xml()) +
          ", x''),"
          "(15, 1005, 1, 2, 0, 70, 49, 33, '', '', " +
          sql_blob(mini_program_message_xml()) +
          ", x''),"
          "(16, 1006, 1, 2, 0, 60, 49, 62, '', '', " +
          sql_blob(pat_message_xml()) + ", x'');");
}

void create_contacts_db(const std::filesystem::path& path) {
  sqlite_fixture db(path);
  db.exec("create table contact("
          "id integer,"
          "username text,"
          "nick_name text,"
          "remark text,"
          "alias text,"
          "province text,"
          "city text,"
          "big_head_url text,"
          "small_head_url text,"
          "extra_buffer blob);");
  db.exec("create table chat_room(id integer, username text, owner text, ext_buffer blob);");
  db.exec("create table chatroom_member(room_id integer, member_id integer);");
  db.exec("insert into contact values"
          "(1, 'room@chatroom', 'Room Nick', 'C++ Joie de Coding', '', '', '', '', '', x''),"
          "(2, 'alice', 'Alice Nick', 'Alice Remark', 'alice_alias', "
          "'Guangdong', 'Shenzhen', '', '', x''),"
          "(3, 'self_user', 'Self Nick', '', '', '', '', '', '', "
          "x'32085368616E676861693A065075646F6E67'),"
          "(4, 'bob', 'Bob Nick', '', '', '', '', '', '', x'');");
  db.exec("insert into chat_room values(1, 'room@chatroom', 'self_user', x'');");
  db.exec("insert into chatroom_member values(1, 2), (1, 3), (1, 4);");
}

void create_head_images_db(const std::filesystem::path& path) {
  sqlite_fixture db(path);
  db.exec("create table head_image("
          "username text,"
          "md5 text,"
          "image_buffer blob,"
          "update_time integer);");
  db.exec("insert into head_image values"
          "('room@chatroom', 'room_md5', x'89504E470D0A1A0A', 10),"
          "('alice', 'alice_md5', x'FFD8FF00', 20);");
}

std::vector<ksana::core::exported_chat_message> export_group_messages(
  const fixture_paths& paths, int limit_per_table) {
  ksana::core::message_export_options options;
  options.message_db_path = paths.message_db;
  options.contacts_db_path = paths.contacts_db;
  options.head_images_db_path = paths.head_images_db;
  options.avatar_output_dir = paths.avatars;
  options.self_username = "self_user";
  options.limit_per_table = limit_per_table;
  options.group_only = true;
  return ksana::core::export_chat_messages(options);
}

void require(bool condition, std::string_view message) {
  if (!condition) {
    throw std::runtime_error(std::string(message));
  }
}

const ksana::core::exported_chat_message& find_message(
  const std::vector<ksana::core::exported_chat_message>& messages, std::int64_t local_id) {
  const auto iter = std::find_if(messages.begin(), messages.end(), [&](const auto& message) {
    return message.message.local_id == local_id;
  });
  if (iter == messages.end()) {
    throw std::runtime_error("message not found");
  }
  return *iter;
}

void run_activity_snapshot_tests() {
  const fixture_paths paths{};
  constexpr std::int64_t start = 1700000000000LL;
  {
    sqlite_fixture db(paths.message_db);
    db.exec("create table Msg_0(strTalker text, createTime integer, local_id integer, server_id integer,"
            "local_type integer, subType integer, isSend integer, strSender text, content text);"
            "insert into Msg_0 values"
            "('alice',1699999999,1,91,1,0,NULL,'','before'),"
            "('alice',1700000000000,2,92,21474836529,0,NULL,'alice',''),"
            "('alice',1700000000100,3,93,21474836529,NULL,NULL,'me',''),"
            "('alice',1700000000100,4,94,21474836529,6,0,'',''),"
            "('alice',1700000001000,5,95,1,0,1,'','after');");
  }
  ksana::core::message_export_options options;
  options.self_username = "me";
  const ksana::core::chat_history archive({paths.message_db}, options);
  const auto repeated = archive.messages_at("alice", {3, 0, 3, 2, 1});
  require(repeated.size() == 5 && repeated[0].message.local_id == 4 && repeated[2].message.local_id == 4 &&
          repeated[1].message.content == "before", "random access must preserve duplicate positions and order");
  require(!repeated[1].message.direction_known && repeated[3].message.direction_known &&
          repeated[3].message.is_outgoing && repeated[4].message.direction_known && !repeated[4].message.is_outgoing,
    "direction must distinguish absent flags from identified senders");
  // A corrupt row outside the requested range must not even be read.
  {
    sqlite_fixture db(paths.message_db);
    db.exec("update Msg_0 set createTime = 1699999998, content = 'replacement' where local_id = 1;"
            "update Msg_0 set server_id = 999 where local_id = 5;");
  }
  std::vector<int> types;
  archive.visit_timeline("alice", [&](std::int64_t time, int type) {
    require(time == (types.empty() ? start - 1000 : start), "timeline must use the original snapshot");
    types.push_back(type);
    return types.size() < 2;
  });
  require(types == std::vector<int>{1, 49}, "timeline must mask packed types and support early termination");
  require(archive.self_username() == "me" && !archive.contact("alice") && archive.room_members("room@chatroom").empty(),
    "optional roster data must not be fabricated");
  std::vector<std::size_t> visited;
  archive.visit_activity("alice", true, [&](auto position, const auto& message) {
    visited.push_back(position);
    require(message.subtype == (position == 3 ? 6 : 5), "explicit or packed subtype mismatch");
    require(message.create_time_ms == start + (position == 1 ? 0 : 100), "lost millisecond precision");
    return true;
  }, start, start + 1000);
  require(visited == std::vector<std::size_t>{1, 2, 3}, "half-open time slice must retain absolute positions");
  {
    sqlite_fixture db(paths.message_db);
    db.exec("update Msg_0 set local_id = 999 where local_id = 2;");
  }
  for (std::size_t position : {0, 1, 4}) {
    bool rejected = false;
    try {
      (void)archive.messages_at("alice", {position});
    } catch (const std::runtime_error&) {
      rejected = true;
    }
    require(rejected, "must reject reused rowid after timestamp or identity changes");
  }
}

void run_message_exporter_contract_tests() {
  const fixture_paths paths{};
  create_message_db(paths.message_db);
  create_contacts_db(paths.contacts_db);
  create_head_images_db(paths.head_images_db);

  const ksana::core::chat_history archive({paths.message_db}, {});
  std::size_t direct = 0;
  archive.visit_activity("alice", false, [&](std::size_t position, const auto& row) {
    require(position == 0 && row.content.empty() && row.raw_content_hex.empty(),
      "basic activity must not read text bodies");
    ++direct;
    return true;
  });
  require(direct == 1, "activity must stay within the requested thread");
  archive.visit_activity("alice", true, [&](std::size_t position, const auto& row) {
    require(row.content == "direct chat" && archive.messages_at("alice", {position})[0].message.local_id == 11,
      "keyword and context lookup must address the same row");
    ++direct;
    return false;
  });
  require(direct == 2, "keyword projection should return direct messages");

  const auto messages = export_group_messages(paths, -1);
  require(messages.size() == 6, "group_only should export only chatroom messages");

  ksana::core::message_export_options contact_options;
  contact_options.contacts_db_path = paths.contacts_db;
  const ksana::core::chat_history contacts_archive({paths.message_db}, contact_options);
  std::map<std::string, ksana::core::chat_contact_name_source> name_sources;
  contacts_archive.visit_contact_names(
    [&](const std::string& name, ksana::core::chat_contact_name_source source) {
      name_sources[name] = source;
      return true;
    });
  require(name_sources["Alice Nick"] == ksana::core::chat_contact_name_source::nickname,
    "nickname source mismatch");
  require(name_sources["Alice Remark"] == ksana::core::chat_contact_name_source::remark,
    "remark source mismatch");
  require(name_sources.contains("Bob Nick")
      && name_sources["Bob Nick"] == ksana::core::chat_contact_name_source::nickname,
    "missing remark contact nickname mismatch");
  require(!name_sources.contains(""), "empty remark must not be visited");
  require(!name_sources.contains("Room Nick") && !name_sources.contains("C++ Joie de Coding"),
    "room profile must not be visited as a contact");
  std::size_t visited = 0;
  contacts_archive.visit_contact_names(
    [&](const std::string&, ksana::core::chat_contact_name_source) { return ++visited < 1; });
  require(visited == 1, "contact visit must stop when the visitor returns false");

  const auto& incoming = find_message(messages, 10);
  require(incoming.message.conversation == "room@chatroom", "conversation id should resolve");
  require(incoming.message.sender == "alice", "sender id should resolve");
  require(incoming.message.content == "hello group", "group sender prefix should be removed");
  require(incoming.message.is_group, "group message should be marked as group");
  require(!incoming.message.is_outgoing, "incoming group message should stay incoming");
  require(incoming.enrichment.room.has_value(), "room profile should be attached");
  require(incoming.enrichment.room->display_name == "C++ Joie de Coding", "room name mismatch");
  require(incoming.enrichment.sender.has_value(), "sender profile should be attached");
  require(incoming.enrichment.sender->display_name == "Alice Remark", "sender display mismatch");
  require(incoming.enrichment.sender->province == "Guangdong", "sender province mismatch");
  require(incoming.enrichment.sender->city == "Shenzhen", "sender city mismatch");
  require(incoming.enrichment.sender_is_room_member == true, "sender membership mismatch");
  require(incoming.enrichment.conversation_avatar.has_value(), "room avatar should be attached");
  require(incoming.enrichment.conversation_avatar->byte_size == 8, "room avatar size mismatch");
  require(std::filesystem::is_regular_file(incoming.enrichment.conversation_avatar->path),
    "room avatar file should be written");
  require(incoming.enrichment.sender_avatar.has_value(), "sender avatar should be attached");

  const auto& outgoing = find_message(messages, 12);
  require(outgoing.message.is_outgoing, "self username should mark message as outgoing");
  require(outgoing.message.content == "outgoing group", "self prefix should be removed");
  require(outgoing.message.bytes_extra_hex == "0102", "bytesExtra should be preserved as hex");

  const auto& referenced = find_message(messages, 13);
  require(referenced.message.kind == ksana::core::chat_message_kind::app,
    "refermsg subtype should stay app");
  require(referenced.message.app.has_value(), "refermsg app should be parsed");
  require(referenced.message.app->kind == ksana::core::chat_message_app_kind::reference,
    "refermsg app kind mismatch");
  require(referenced.message.app->url.empty(), "self-closing app url should stay empty");
  require(referenced.message.reference.has_value(), "refermsg should be parsed");
  require(referenced.message.reference->source_username == "bob", "refermsg source mismatch");
  require(
    referenced.message.reference->source_display_name == "Bob", "refermsg display name mismatch");
  require(referenced.message.reference->source_content == "quoted & escaped",
    "refermsg content should decode xml entities");
  require(referenced.message.reference->source_server_id == "777", "refermsg svrid mismatch");
  require(referenced.message.reference->source_type == 1, "refermsg type mismatch");

  const auto& revoked = find_message(messages, 14);
  require(revoked.message.kind == ksana::core::chat_message_kind::system,
    "sysmsg should be classified as system");
  require(revoked.message.system.has_value(), "sysmsg should be parsed");
  require(revoked.message.system->type == "revokemsg", "sysmsg type mismatch");
  require(revoked.message.system->revoke_session == "room@chatroom", "revoke session mismatch");
  require(revoked.message.system->revoke_message_id == "888", "revoke msgid mismatch");
  require(revoked.message.system->revoke_replace_message == "Alice recalled a message",
    "revoke replacement mismatch");

  const auto& mini_program = find_message(messages, 15);
  require(mini_program.message.app.has_value(), "mini program app should be parsed");
  require(mini_program.message.app->kind == ksana::core::chat_message_app_kind::mini_program,
    "mini program kind mismatch");
  require(mini_program.message.app->title == "mini title",
    "appmsg attributes containing slash should not block parsing");
  require(mini_program.message.app->url.empty(), "self-closing app url should stay empty");
  require(mini_program.message.app->mini_program_username == "gh_mini@app",
    "mini program username mismatch");
  require(mini_program.message.app->mini_program_app_id == "wx123",
    "mini program appid mismatch");
  require(mini_program.message.app->mini_program_page_path == "pages/index?x=1",
    "mini program page path mismatch");
  require(mini_program.message.app->mini_program_service_type == 1,
    "mini program service type mismatch");

  const auto& pat = find_message(messages, 16);
  require(pat.message.app.has_value(), "pat app should be parsed");
  require(pat.message.app->kind == ksana::core::chat_message_app_kind::pat, "pat kind mismatch");
  require(pat.message.app->pat_from_username == "alice", "pat source mismatch");
  require(pat.message.app->pat_chat_username == "room@chatroom", "pat chat mismatch");
  require(pat.message.app->pat_patted_username == "bob", "pat target mismatch");
  require(pat.message.app->pat_suffix == "waves", "pat suffix mismatch");
  require(pat.message.app->pat_template == "\"${alice}\" patted \"${bob}\"",
    "pat template mismatch");

  std::size_t callback_count = 0;
  ksana::core::message_export_options options;
  options.message_db_path = paths.message_db;
  options.group_only = true;
  options.limit_per_table = 1;
  ksana::core::export_chat_messages(options, [&](ksana::core::exported_chat_message message) {
    require(message.message.is_group, "callback API should respect group_only");
    ++callback_count;
  });
  require(callback_count == 1, "callback API should respect positive limit_per_table");

  ksana::core::chat_room_member_export_options member_options;
  member_options.contacts_db_path = paths.contacts_db;
  member_options.room_display_name = "C++ Joie de Coding";

  const auto members = ksana::core::export_chat_room_members(member_options);
  require(members.size() == 3, "room member export should return chatroom members");
  require(members[0].room.display_name == "C++ Joie de Coding", "member room name mismatch");
  require(members[0].contact.username == "alice", "first member username mismatch");
  require(members[0].contact.province == "Guangdong", "first member province mismatch");
  require(members[0].contact.city == "Shenzhen", "first member city mismatch");
  require(members[1].contact.username == "bob", "second member username mismatch");
  require(members[1].contact.city.empty(), "second member city should stay unknown");
  require(members[2].contact.username == "self_user", "third member username mismatch");
  require(members[2].contact.province == "Shanghai", "extra_buffer province mismatch");
  require(members[2].contact.city == "Pudong", "extra_buffer city mismatch");

  const auto city_stats = ksana::core::summarize_chat_room_member_cities(member_options);
  require(city_stats.size() == 3, "city stats should include known and unknown locations");
  require(city_stats[0].member_count == 1, "city stat count mismatch");
  require(city_stats[0].province.empty(), "unknown province should sort before named provinces");
  require(city_stats[0].city.empty(), "unknown city should stay empty");
  require(city_stats[1].province == "Guangdong", "known province mismatch");
  require(city_stats[1].city == "Shenzhen", "known city mismatch");
  require(city_stats[1].member_count == 1, "known city count mismatch");
  require(city_stats[2].province == "Shanghai", "extra_buffer stat province mismatch");
  require(city_stats[2].city == "Pudong", "extra_buffer stat city mismatch");
  require(city_stats[2].member_count == 1, "extra_buffer stat count mismatch");

  ksana::core::chat_room_member_city_stat_options stat_options;
  stat_options.members = member_options;
  stat_options.include_unknown_location = false;
  const auto known_city_stats = ksana::core::summarize_chat_room_member_cities(stat_options);
  require(known_city_stats.size() == 2, "known-only city stats should skip unknown locations");
  require(known_city_stats[0].province == "Guangdong", "known-only province mismatch");
  require(known_city_stats[0].city == "Shenzhen", "known-only city mismatch");
  require(known_city_stats[1].province == "Shanghai", "known-only extra province mismatch");
  require(known_city_stats[1].city == "Pudong", "known-only extra city mismatch");
}

std::int64_t local_time(int year, int month, int day, int hour) {
  std::tm value{};
  value.tm_year = year - 1900;
  value.tm_mon = month - 1;
  value.tm_mday = day;
  value.tm_hour = hour;
  value.tm_isdst = -1;
  return static_cast<std::int64_t>(std::mktime(&value));
}

void run_message_frequency_tests() {
  const fixture_paths paths{};
  create_message_db(paths.message_db);

  ksana::core::chat_frequency_options options;
  options.message_db_path = paths.message_db;
  options.conversation = "alice";
  auto counts = ksana::core::summarize_chat_message_daily_counts(options);
  require(counts.size() == 1, "alice frequency should have one day");
  require(counts[0].count == 1, "alice frequency count mismatch");
  require(counts[0].day >= -1 && counts[0].day <= 0, "alice frequency day mismatch");

  options.from_time = 201;
  require(ksana::core::summarize_chat_message_daily_counts(options).empty(),
    "from_time should be inclusive lower bound");
  options.from_time = 0;
  options.to_time = 200;
  require(ksana::core::summarize_chat_message_daily_counts(options).empty(),
    "to_time should be exclusive upper bound");

  ksana::core::chat_frequency_options group_options;
  group_options.message_db_path = paths.message_db;
  group_options.conversation = "room@chatroom";
  const auto group_counts = ksana::core::summarize_chat_message_daily_counts(group_options);
  require(group_counts.size() == 1 && group_counts[0].count == 6,
    "group frequency mismatch");

  const auto frequency_db = paths.root / "frequency.db";
  {
    sqlite_fixture db(frequency_db);
    db.exec("create table Name2Id(rowid integer primary key, user_name text);"
            "insert into Name2Id(rowid, user_name) values(1, 'alice'), (2, 'bob');");
    const auto alice_table = "Msg_" + ksana::core::wechat_md5_hex("alice");
    db.exec("create table \"" + alice_table + "\"(createTime integer, strTalker text);");
    const auto day_a = local_time(2026, 3, 1, 12);
    const auto day_b = local_time(2026, 3, 2, 12);
    const auto day_c = local_time(2026, 3, 5, 12);
    db.exec("insert into \"" + alice_table + "\" values(" + std::to_string(day_a) +
            ", ''),(" + std::to_string(day_a) + ", ''),(" + std::to_string(day_a) + ", ''),(" +
            std::to_string(day_b) + ", ''),(" + std::to_string(day_c) + ", ''),(" +
            std::to_string(day_c) + ", '');");
    db.exec("create table Msg_1(createTime integer, strTalker text);");
    const auto day_d = local_time(2026, 3, 6, 12);
    db.exec("insert into Msg_1 values(" + std::to_string(day_d) +
            ", 'alice'),(" + std::to_string(day_d) + ", 'bob');");
  }

  ksana::core::chat_frequency_options named;
  named.message_db_path = frequency_db;
  named.conversation = "alice";
  const auto named_counts = ksana::core::summarize_chat_message_daily_counts(named);
  require(named_counts.size() == 4, "multi-day frequency should have four days");
  require(named_counts[0].count == 3 && named_counts[1].count == 1 &&
            named_counts[2].count == 2 && named_counts[3].count == 1,
    "multi-day frequency counts mismatch");

  named.from_time = local_time(2026, 3, 2, 0);
  named.to_time = local_time(2026, 3, 6, 0);
  const auto filtered_counts = ksana::core::summarize_chat_message_daily_counts(named);
  require(filtered_counts.size() == 2 && filtered_counts[0].count == 1 &&
            filtered_counts[1].count == 2,
    "filtered multi-day frequency mismatch");

  const ksana::core::chat_history history({frequency_db, frequency_db}, {});
  const auto page = history.page("alice", 0, 10);
  require(page.size() == 7 && page.front().message.create_time == local_time(2026, 3, 1, 12) &&
            page.back().message.create_time == local_time(2026, 3, 6, 12),
    "history should merge hashed and mixed tables without counting repeated paths twice");
  require(history.page("alice", 7, 10).empty() && history.page("unknown", 0, 1).empty(),
    "missing or exhausted conversations must stop paging");
  const auto daily = history.daily_counts("alice", named.from_time, named.to_time);
  require(daily.size() == 2 && daily.front().count == 1 && daily.back().count == 2,
    "history daily counts must respect the half-open date range");

  named.conversation = "bob";
  named.from_time = 0;
  named.to_time = 0;
  const auto bob_counts = ksana::core::summarize_chat_message_daily_counts(named);
  require(bob_counts.size() == 1 && bob_counts[0].count == 1, "bob frequency mismatch");
}

} // namespace

int main() {
  try {
    run_activity_snapshot_tests();
    run_message_exporter_contract_tests();
    run_message_frequency_tests();
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
