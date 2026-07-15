#include "bridge_state.h"

#include <sqlite3.h>

#include <windows.h>
#include <dpapi.h>

#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace ksana::bridge {
namespace {

class statement {
public:
  statement(sqlite3* db, std::string_view sql) {
    if (sqlite3_prepare_v2(db, sql.data(), static_cast<int>(sql.size()), &value_, nullptr) !=
        SQLITE_OK) {
      throw std::runtime_error("sqlite prepare failed: " + std::string(sqlite3_errmsg(db)));
    }
  }
  statement(const statement&) = delete;
  statement& operator=(const statement&) = delete;
  ~statement() { sqlite3_finalize(value_); }
  [[nodiscard]] sqlite3_stmt* get() const noexcept { return value_; }

private:
  sqlite3_stmt* value_ = nullptr;
};

class local_blob {
public:
  ~local_blob() {
    if (value_.pbData != nullptr) {
      LocalFree(value_.pbData);
    }
  }
  [[nodiscard]] DATA_BLOB* out() noexcept { return &value_; }
  [[nodiscard]] const DATA_BLOB& get() const noexcept { return value_; }

private:
  DATA_BLOB value_{};
};

std::int64_t epoch_seconds() {
  return std::chrono::duration_cast<std::chrono::seconds>(
    std::chrono::system_clock::now().time_since_epoch())
    .count();
}

void execute(sqlite3* db, std::string_view sql) {
  char* error = nullptr;
  if (sqlite3_exec(db, sql.data(), nullptr, nullptr, &error) != SQLITE_OK) {
    const std::string detail = error == nullptr ? sqlite3_errmsg(db) : error;
    sqlite3_free(error);
    throw std::runtime_error("sqlite execute failed: " + detail);
  }
}

void bind_text(sqlite3_stmt* stmt, int index, std::string_view value) {
  if (sqlite3_bind_text(stmt,
        index,
        value.data(),
        static_cast<int>(value.size()),
        SQLITE_TRANSIENT) != SQLITE_OK) {
    throw std::runtime_error("sqlite text bind failed");
  }
}

std::string column_text(sqlite3_stmt* stmt, int index) {
  const auto* value = sqlite3_column_text(stmt, index);
  const int size = sqlite3_column_bytes(stmt, index);
  if (value == nullptr || size <= 0) {
    return {};
  }
  return std::string(reinterpret_cast<const char*>(value), static_cast<std::size_t>(size));
}

std::vector<std::byte> protect_content(std::string_view content) {
  DATA_BLOB input{};
  input.cbData = static_cast<DWORD>(content.size());
  input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(content.data()));

  local_blob output;
  if (!CryptProtectData(&input,
        L"ksana bridge queued message",
        nullptr,
        nullptr,
        nullptr,
        CRYPTPROTECT_UI_FORBIDDEN,
        output.out())) {
    throw std::runtime_error("CryptProtectData failed");
  }
  const auto& blob = output.get();
  const auto* begin = reinterpret_cast<const std::byte*>(blob.pbData);
  return std::vector<std::byte>(begin, begin + blob.cbData);
}

std::string unprotect_content(const void* data, int size) {
  if (data == nullptr || size <= 0) {
    return {};
  }
  DATA_BLOB input{};
  input.cbData = static_cast<DWORD>(size);
  input.pbData = reinterpret_cast<BYTE*>(const_cast<void*>(data));

  local_blob output;
  if (!CryptUnprotectData(
        &input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, output.out())) {
    throw std::runtime_error("CryptUnprotectData failed");
  }
  const auto& blob = output.get();
  return std::string(reinterpret_cast<const char*>(blob.pbData), blob.cbData);
}

void require_done(sqlite3* db, sqlite3_stmt* stmt) {
  if (sqlite3_step(stmt) != SQLITE_DONE) {
    throw std::runtime_error("sqlite statement failed: " + std::string(sqlite3_errmsg(db)));
  }
}

} // namespace

bridge_state::bridge_state(const std::filesystem::path& path) {
  if (!path.parent_path().empty()) {
    std::filesystem::create_directories(path.parent_path());
  }
  const auto path_u8 = path.u8string();
  const std::string path_utf8(path_u8.begin(), path_u8.end());
  if (sqlite3_open_v2(path_utf8.c_str(),
        &db_,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr) != SQLITE_OK) {
    const std::string detail = db_ == nullptr ? "unknown" : sqlite3_errmsg(db_);
    if (db_ != nullptr) {
      sqlite3_close(db_);
      db_ = nullptr;
    }
    throw std::runtime_error("failed to open bridge state database: " + detail);
  }

  execute(db_, "pragma journal_mode=wal;");
  execute(db_, "pragma synchronous=full;");
  execute(db_, "pragma busy_timeout=5000;");
  execute(db_,
    "create table if not exists bridge_meta("
    "key text primary key, value text not null);"
    "create table if not exists bridge_delivery("
    "identity text primary key,"
    "source_room text not null,"
    "target_room text not null,"
    "sender text not null,"
    "source_server_id integer not null,"
    "source_create_time integer not null,"
    "content_protected blob,"
    "status text not null,"
    "attempts integer not null default 0,"
    "next_attempt_at integer not null default 0,"
    "last_detail text not null default '',"
    "created_at integer not null,"
    "updated_at integer not null);"
    "create index if not exists bridge_delivery_pending "
    "on bridge_delivery(status,next_attempt_at,created_at);");
}

bridge_state::~bridge_state() {
  if (db_ != nullptr) {
    sqlite3_close(db_);
  }
}

bool bridge_state::source_initialized(const std::string& source_key) const {
  statement query(db_, "select value from bridge_meta where key=?1;");
  bind_text(query.get(), 1, "source:" + source_key);
  return sqlite3_step(query.get()) == SQLITE_ROW;
}

void bridge_state::mark_source_initialized(const std::string& source_key) {
  statement query(db_,
    "insert into bridge_meta(key,value) values(?1,'1') "
    "on conflict(key) do update set value=excluded.value;");
  bind_text(query.get(), 1, "source:" + source_key);
  require_done(db_, query.get());
}

bool bridge_state::observe(const route_decision& decision,
  const ksana::core::chat_message& message,
  bool baseline) {
  const auto protected_content = baseline ? std::vector<std::byte>{}
                                          : protect_content(decision.relay_content);
  statement insert(db_,
    "insert or ignore into bridge_delivery("
    "identity,source_room,target_room,sender,source_server_id,source_create_time,"
    "content_protected,status,created_at,updated_at) "
    "values(?1,?2,?3,?4,?5,?6,?7,?8,?9,?9);");
  bind_text(insert.get(), 1, decision.identity);
  bind_text(insert.get(), 2, decision.source_room);
  bind_text(insert.get(), 3, decision.target_room);
  bind_text(insert.get(), 4, message.sender);
  sqlite3_bind_int64(insert.get(), 5, message.server_id);
  sqlite3_bind_int64(insert.get(), 6, message.create_time);
  if (protected_content.empty()) {
    sqlite3_bind_null(insert.get(), 7);
  } else {
    sqlite3_bind_blob(insert.get(),
      7,
      protected_content.data(),
      static_cast<int>(protected_content.size()),
      SQLITE_TRANSIENT);
  }
  bind_text(insert.get(), 8, baseline ? "baseline" : "pending");
  sqlite3_bind_int64(insert.get(), 9, epoch_seconds());
  require_done(db_, insert.get());
  return sqlite3_changes(db_) > 0;
}

std::vector<pending_delivery> bridge_state::pending(std::size_t limit) const {
  statement query(db_,
    "select identity,source_room,target_room,content_protected,attempts "
    "from bridge_delivery "
    "where status in ('pending','failed') and next_attempt_at<=?1 "
    "order by created_at,identity limit ?2;");
  sqlite3_bind_int64(query.get(), 1, epoch_seconds());
  sqlite3_bind_int64(query.get(), 2, static_cast<sqlite3_int64>(limit));

  std::vector<pending_delivery> result;
  while (sqlite3_step(query.get()) == SQLITE_ROW) {
    result.push_back({
      .identity = column_text(query.get(), 0),
      .source_room = column_text(query.get(), 1),
      .target_room = column_text(query.get(), 2),
      .content = unprotect_content(
        sqlite3_column_blob(query.get(), 3), sqlite3_column_bytes(query.get(), 3)),
      .attempts = sqlite3_column_int(query.get(), 4),
    });
  }
  return result;
}

void bridge_state::mark_delivered(const std::string& identity, std::string_view detail) {
  statement update(db_,
    "update bridge_delivery set status='delivered',last_detail=?2,updated_at=?3 "
    "where identity=?1;");
  bind_text(update.get(), 1, identity);
  bind_text(update.get(), 2, detail);
  sqlite3_bind_int64(update.get(), 3, epoch_seconds());
  require_done(db_, update.get());
}

void bridge_state::mark_failed(const std::string& identity, std::string_view error) {
  statement read(db_, "select attempts from bridge_delivery where identity=?1;");
  bind_text(read.get(), 1, identity);
  int attempts = 0;
  if (sqlite3_step(read.get()) == SQLITE_ROW) {
    attempts = sqlite3_column_int(read.get(), 0);
  }
  const int next_attempt = attempts + 1;
  const int exponent = std::min(next_attempt, 8);
  const auto delay = std::min<std::int64_t>(300, std::int64_t{1} << exponent);
  const auto status = next_attempt >= 10 ? "dead_letter" : "failed";

  statement update(db_,
    "update bridge_delivery set status=?2,attempts=?3,next_attempt_at=?4,"
    "last_detail=?5,updated_at=?6 where identity=?1;");
  bind_text(update.get(), 1, identity);
  bind_text(update.get(), 2, status);
  sqlite3_bind_int(update.get(), 3, next_attempt);
  sqlite3_bind_int64(update.get(), 4, epoch_seconds() + delay);
  bind_text(update.get(), 5, error);
  sqlite3_bind_int64(update.get(), 6, epoch_seconds());
  require_done(db_, update.get());
}

} // namespace ksana::bridge
