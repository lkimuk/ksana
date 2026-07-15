#include <ksana/core/database_snapshot.h>
#include <ksana/core/decryptor.h>
#include <ksana/core/key_cache.h>
#include <ksana/core/message_exporter.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_set>
#include <vector>

namespace {

struct options {
  std::filesystem::path message_db;
  std::filesystem::path key_cache;
  std::filesystem::path work_dir;
  std::string self_username;
  int poll_ms = 500;
  bool once = false;
  bool emit_existing = false;
  bool include_content = false;
};

struct file_stamp {
  bool exists = false;
  std::uintmax_t size = 0;
  std::filesystem::file_time_type modified{};

  bool operator==(const file_stamp&) const = default;
};

struct database_stamp {
  file_stamp database;
  file_stamp wal;

  bool operator==(const database_stamp&) const = default;
};

[[noreturn]] void usage(std::string_view error = {}) {
  if (!error.empty()) {
    std::cerr << "error: " << error << "\n\n";
  }
  std::cerr
    << "usage: watch_live_messages <message.db> <key-cache> <work-dir> [options]\n"
       "\n"
       "options:\n"
       "  --poll-ms <milliseconds>  Poll interval, default 500\n"
       "  --self-username <wxid>     Mark messages from this account as outgoing\n"
       "  --once                    Scan once and exit\n"
       "  --emit-existing           Emit current messages instead of using them as baseline\n"
       "  --include-content         Include message content in JSON output\n";
  throw std::invalid_argument("invalid command line");
}

int parse_positive_int(std::string_view text, std::string_view name) {
  try {
    const int value = std::stoi(std::string(text));
    if (value <= 0) {
      usage(std::string(name) + " must be positive");
    }
    return value;
  }
  catch (const std::exception&) {
    usage(std::string("invalid value for ") + std::string(name));
  }
}

options parse_options(int argc, char** argv) {
  if (argc < 4) {
    usage();
  }

  options result{
    .message_db = argv[1],
    .key_cache = argv[2],
    .work_dir = argv[3],
  };

  for (int index = 4; index < argc; ++index) {
    const std::string_view arg(argv[index]);
    if (arg == "--poll-ms") {
      if (++index >= argc) {
        usage("--poll-ms requires a value");
      }
      result.poll_ms = parse_positive_int(argv[index], "--poll-ms");
    } else if (arg == "--self-username") {
      if (++index >= argc) {
        usage("--self-username requires a value");
      }
      result.self_username = argv[index];
    } else if (arg == "--once") {
      result.once = true;
    } else if (arg == "--emit-existing") {
      result.emit_existing = true;
    } else if (arg == "--include-content") {
      result.include_content = true;
    } else {
      usage(std::string("unknown option: ") + std::string(arg));
    }
  }

  return result;
}

file_stamp stamp_file(const std::filesystem::path& path) {
  std::error_code error;
  const bool exists = std::filesystem::is_regular_file(path, error);
  if (error || !exists) {
    return {};
  }

  file_stamp result;
  result.exists = true;
  result.size = std::filesystem::file_size(path, error);
  if (error) {
    result.size = 0;
    error.clear();
  }
  result.modified = std::filesystem::last_write_time(path, error);
  if (error) {
    result.modified = {};
  }
  return result;
}

database_stamp stamp_database(const std::filesystem::path& database) {
  return {
    .database = stamp_file(database),
    .wal = stamp_file(ksana::core::database_sidecar_path(database, "-wal")),
  };
}

std::string json_escape(std::string_view value) {
  std::string output;
  output.reserve(value.size() + 16);
  for (const unsigned char byte : value) {
    switch (byte) {
    case '"':
      output += "\\\"";
      break;
    case '\\':
      output += "\\\\";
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
      if (byte < 0x20) {
        constexpr char digits[] = "0123456789abcdef";
        output += "\\u00";
        output.push_back(digits[(byte >> 4) & 0x0f]);
        output.push_back(digits[byte & 0x0f]);
      } else {
        output.push_back(static_cast<char>(byte));
      }
    }
  }
  return output;
}

std::string message_identity(const ksana::core::chat_message& message) {
  if (message.server_id != 0) {
    return "server:" + std::to_string(message.server_id);
  }
  return "local:" + message.source_database + ':' + message.source_table + ':' +
         std::to_string(message.local_id) + ':' + std::to_string(message.create_time);
}

void emit_message(const ksana::core::chat_message& message, bool include_content) {
  std::cout << "{\"event\":\"message\",\"identity\":\""
            << json_escape(message_identity(message)) << "\",\"database\":\""
            << json_escape(message.source_database) << "\",\"table\":\""
            << json_escape(message.source_table) << "\",\"local_id\":" << message.local_id
            << ",\"server_id\":" << message.server_id << ",\"create_time\":"
            << message.create_time << ",\"conversation\":\""
            << json_escape(message.conversation) << "\",\"sender\":\""
            << json_escape(message.sender) << "\",\"outgoing\":"
            << (message.is_outgoing ? "true" : "false") << ",\"kind\":\""
            << ksana::core::chat_message_kind_name(message.kind) << '"';
  if (include_content) {
    std::cout << ",\"content\":\"" << json_escape(message.content) << '"';
  }
  std::cout << "}\n";
  std::cout.flush();
}

class live_message_probe {
public:
  explicit live_message_probe(options options)
    : options_(std::move(options)),
      snapshot_db_(options_.work_dir / "snapshot" / options_.message_db.filename()),
      decrypted_db_(options_.work_dir / (options_.message_db.filename().string() + ".sqlite")) {
    if (!std::filesystem::is_regular_file(options_.message_db)) {
      throw std::runtime_error("message database not found: " + options_.message_db.string());
    }

    const ksana::core::key_cache_store cache(options_.key_cache);
    const auto entries = cache.load();
    const auto validated = ksana::core::validate_cached_keys({options_.message_db}, entries);
    if (validated.candidates.empty()) {
      throw std::runtime_error(
        "key cache does not contain a key valid for: " + options_.message_db.string() +
        " (loaded entries: " + std::to_string(entries.size()) + ")");
    }
    key_ = validated.candidates.front();
  }

  void run() {
    std::cerr << "watching: " << options_.message_db << '\n';
    std::cerr << "work dir: " << options_.work_dir << '\n';
    std::cerr << "content: " << (options_.include_content ? "included" : "metadata only") << '\n';

    scan(options_.emit_existing);
    if (options_.once) {
      return;
    }

    auto previous = stamp_database(options_.message_db);
    while (true) {
      std::this_thread::sleep_for(std::chrono::milliseconds(options_.poll_ms));
      const auto current = stamp_database(options_.message_db);
      if (current == previous) {
        continue;
      }

      previous = current;
      std::this_thread::sleep_for(std::chrono::milliseconds(150));
      try {
        scan(true);
      }
      catch (const std::exception& error) {
        std::cerr << "scan failed; will retry after the next database change: " << error.what()
                  << '\n';
      }
    }
  }

private:
  void refresh_snapshot() const {
    std::filesystem::create_directories(snapshot_db_.parent_path());
    std::error_code ignored;
    std::filesystem::remove(snapshot_db_, ignored);
    std::filesystem::remove(
      ksana::core::database_sidecar_path(snapshot_db_, "-wal"), ignored);
    std::filesystem::remove(
      ksana::core::database_sidecar_path(snapshot_db_, "-shm"), ignored);

    ksana::core::create_database_snapshots({{
      .source_path = options_.message_db,
      .snapshot_path = snapshot_db_,
    }});
  }

  void scan(bool emit_new) {
    const auto started = std::chrono::steady_clock::now();
    refresh_snapshot();
    const auto wal = ksana::core::decrypt_database_with_wal(snapshot_db_, decrypted_db_, key_);

    auto messages = ksana::core::export_chat_messages({
      .message_db_path = decrypted_db_,
      .self_username = options_.self_username,
      .limit_per_table = 200,
      .group_only = true,
    });
    std::ranges::sort(messages, [](const auto& left, const auto& right) {
      if (left.message.create_time != right.message.create_time) {
        return left.message.create_time < right.message.create_time;
      }
      return left.message.local_id < right.message.local_id;
    });

    std::size_t emitted = 0;
    for (const auto& exported : messages) {
      const auto identity = message_identity(exported.message);
      const bool inserted = seen_.insert(identity).second;
      if (inserted && emit_new) {
        emit_message(exported.message, options_.include_content);
        ++emitted;
      }
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - started);
    std::cerr << "scan complete: messages=" << messages.size() << " new=" << emitted
              << " elapsed_ms=" << elapsed.count() << " wal_applied="
              << (wal.wal_applied ? "yes" : "no") << '\n';
  }

  options options_;
  std::filesystem::path snapshot_db_;
  std::filesystem::path decrypted_db_;
  ksana::key_candidate key_;
  std::unordered_set<std::string> seen_;
};

} // namespace

int main(int argc, char** argv) try {
  live_message_probe(parse_options(argc, argv)).run();
  return 0;
} catch (const std::invalid_argument&) {
  return 2;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}
