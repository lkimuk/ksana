#include <ksana/ksana.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

struct verify_options {
  bool all_mode = false;
  bool allow_unsafe_output = false;
  bool dry_run = false;
  bool explain_risk = false;
  bool no_scan = false;
  bool save_key_cache = false;
  bool clear_key_cache = false;
  bool snapshot_first = false;
  int copy_delay_ms = 0;
  std::optional<std::size_t> max_dbs;
  std::optional<std::filesystem::path> audit_log_path;
  std::optional<std::filesystem::path> cleanup_report_path;
  std::optional<std::filesystem::path> key_cache_path;
  std::optional<std::filesystem::path> plan_json_path;
  std::optional<std::filesystem::path> snapshot_dir;
  std::vector<std::string> db_name_filters;
  std::filesystem::path output_dir = std::filesystem::current_path() / "build" / "verify_output";
  std::vector<std::filesystem::path> inputs;
};

struct database_target {
  std::filesystem::path source_path;
  std::filesystem::path working_path;
};

struct generated_artifact {
  std::string kind;
  std::filesystem::path path;
  bool sensitive = true;
};

struct cached_key_entry {
  ksana::salt_type salt;
  ksana::key_type key;
};

struct cached_key_result {
  std::vector<ksana::key_candidate> candidates;
  std::set<std::filesystem::path> covered_paths;
};

std::string json_escape(std::string_view value) {
  std::string output;
  output.reserve(value.size());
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

class audit_log {
public:
  audit_log() = default;

  explicit audit_log(std::optional<std::filesystem::path> path) : path_(std::move(path)) {
    if (path_ && !path_->parent_path().empty()) {
      std::filesystem::create_directories(path_->parent_path());
    }
  }

  void write(std::string_view event,
    std::string_view operation,
    std::string_view target,
    std::string_view result,
    std::string_view reason = {},
    std::string_view output = {},
    std::uintmax_t bytes = 0,
    bool sensitive = false) const {
    if (!path_) {
      return;
    }

    std::ofstream log(*path_, std::ios::app);
    if (!log) {
      throw std::runtime_error("failed to open audit log: " + path_->string());
    }

    log << "{\"event\":\"" << json_escape(event) << "\",\"operation\":\"" << json_escape(operation)
        << "\",\"target\":\"" << json_escape(target) << "\",\"result\":\"" << json_escape(result)
        << "\",\"reason\":\"" << json_escape(reason) << "\",\"output\":\"" << json_escape(output)
        << "\",\"bytes\":" << bytes << ",\"sensitive\":" << (sensitive ? "true" : "false") << "}\n";
  }

private:
  std::optional<std::filesystem::path> path_;
};

void print_usage() {
  std::cerr << "usage: verify_dbs [--all] [--dry-run] [--explain-risk] [--audit-log <path>]\n"
               "                  [--key-cache <path>] [--save-key-cache] [--no-scan]\n"
               "                  [--clear-key-cache]\n"
               "                  [--snapshot-first] [--snapshot-dir <path>]\n"
               "                  [--cleanup-report <path>]\n"
               "                  [--plan-json <path>]\n"
               "                  [--allow-unsafe-output]\n"
               "                  [--db-name <filename>] [--max-dbs <count>]\n"
               "                  [--copy-delay-ms <milliseconds>]\n"
               "                  [--output-dir <path>] [db-file-or-directory] [...]\n";
}

verify_options parse_options(int argc, char** argv) {
  verify_options options;
  for (int index = 1; index < argc; ++index) {
    const std::string_view arg = argv[index];
    const auto require_value = [&](std::string_view name) -> std::filesystem::path {
      if (index + 1 >= argc) {
        throw std::invalid_argument(std::string(name) + " requires a value");
      }
      ++index;
      return std::filesystem::path(argv[index]);
    };
    const auto require_number = [&](std::string_view name) -> std::size_t {
      const auto value_path = require_value(name);
      const auto value_string = value_path.string();
      if (value_string.empty() || value_string.front() == '-') {
        throw std::invalid_argument(std::string(name) + " requires a non-negative integer");
      }
      try {
        return static_cast<std::size_t>(std::stoull(value_string));
      }
      catch (const std::exception&) {
        throw std::invalid_argument(std::string(name) + " requires a non-negative integer");
      }
    };

    if (arg == "--all") {
      options.all_mode = true;
    }
    else if (arg == "--allow-unsafe-output") {
      options.allow_unsafe_output = true;
    }
    else if (arg == "--dry-run") {
      options.dry_run = true;
    }
    else if (arg == "--explain-risk") {
      options.explain_risk = true;
    }
    else if (arg == "--no-scan") {
      options.no_scan = true;
    }
    else if (arg == "--save-key-cache") {
      options.save_key_cache = true;
    }
    else if (arg == "--clear-key-cache") {
      options.clear_key_cache = true;
    }
    else if (arg == "--snapshot-first") {
      options.snapshot_first = true;
    }
    else if (arg == "--audit-log") {
      options.audit_log_path = require_value(arg);
    }
    else if (arg == "--cleanup-report") {
      options.cleanup_report_path = require_value(arg);
    }
    else if (arg == "--plan-json") {
      options.plan_json_path = require_value(arg);
    }
    else if (arg == "--db-name") {
      options.db_name_filters.push_back(require_value(arg).filename().string());
    }
    else if (arg == "--max-dbs") {
      const auto value = require_number(arg);
      if (value == 0) {
        throw std::invalid_argument("--max-dbs must be greater than 0");
      }
      options.max_dbs = value;
    }
    else if (arg == "--copy-delay-ms") {
      const auto value = require_number(arg);
      if (value > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument("--copy-delay-ms is too large");
      }
      options.copy_delay_ms = static_cast<int>(value);
    }
    else if (arg == "--key-cache") {
      options.key_cache_path = require_value(arg);
    }
    else if (arg == "--output-dir") {
      options.output_dir = require_value(arg);
    }
    else if (arg == "--snapshot-dir") {
      options.snapshot_dir = require_value(arg);
      options.snapshot_first = true;
    }
    else if (!arg.empty() && arg[0] == '-') {
      throw std::invalid_argument("unknown option: " + std::string(arg));
    }
    else {
      options.inputs.emplace_back(argv[index]);
    }
  }

  if (options.no_scan && !options.key_cache_path) {
    throw std::invalid_argument("--no-scan requires --key-cache");
  }
  if (options.save_key_cache && !options.key_cache_path) {
    throw std::invalid_argument("--save-key-cache requires --key-cache");
  }
  if (options.clear_key_cache && !options.key_cache_path) {
    throw std::invalid_argument("--clear-key-cache requires --key-cache");
  }
  return options;
}

bool db_name_matches_filters(
  const std::filesystem::path& path, const std::vector<std::string>& filters) {
  if (filters.empty()) {
    return true;
  }
  const auto filename = path.filename().string();
  return std::find(filters.begin(), filters.end(), filename) != filters.end();
}

std::vector<std::filesystem::path> apply_db_filters(
  std::vector<std::filesystem::path> db_paths, const verify_options& options) {
  db_paths.erase(std::remove_if(db_paths.begin(),
                   db_paths.end(),
                   [&](const std::filesystem::path& path) {
                     return !db_name_matches_filters(path, options.db_name_filters);
                   }),
    db_paths.end());

  if (options.max_dbs && db_paths.size() > *options.max_dbs) {
    db_paths.resize(*options.max_dbs);
  }
  return db_paths;
}

std::vector<std::filesystem::path> collect_db_paths(const verify_options& options) {
  std::vector<std::filesystem::path> db_paths;
  if (options.all_mode) {
    db_paths = ksana::core::flatten_databases(ksana::core::discover_databases());
    return apply_db_filters(std::move(db_paths), options);
  }

  if (options.inputs.empty()) {
    db_paths = ksana::core::discover_message_databases();
    return apply_db_filters(std::move(db_paths), options);
  }

  for (const auto& path : options.inputs) {
    if (std::filesystem::is_directory(path)) {
      for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".db") {
          db_paths.push_back(entry.path());
        }
      }
      continue;
    }

    if (std::filesystem::is_regular_file(path)) {
      db_paths.push_back(path);
    }
  }
  return apply_db_filters(std::move(db_paths), options);
}

std::filesystem::path effective_snapshot_dir(const verify_options& options) {
  if (options.snapshot_dir) {
    return *options.snapshot_dir;
  }
  return options.output_dir / "snapshot";
}

std::string lower_ascii(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return value;
}

std::filesystem::path normalized_absolute_path(const std::filesystem::path& path) {
  std::error_code error;
  auto normalized = std::filesystem::weakly_canonical(path, error);
  if (error) {
    normalized = std::filesystem::absolute(path, error);
  }
  return error ? path.lexically_normal() : normalized.lexically_normal();
}

bool same_or_inside(const std::filesystem::path& candidate, const std::filesystem::path& parent) {
  const auto candidate_string = lower_ascii(normalized_absolute_path(candidate).generic_string());
  auto parent_string = lower_ascii(normalized_absolute_path(parent).generic_string());
  while (!parent_string.empty() && parent_string.back() == '/') {
    parent_string.pop_back();
  }
  return candidate_string == parent_string ||
         (candidate_string.size() > parent_string.size() &&
           candidate_string.compare(0, parent_string.size(), parent_string) == 0 &&
           candidate_string[parent_string.size()] == '/');
}

void reject_if_under_source_dirs(const std::filesystem::path& path,
  std::string_view option_name,
  const std::vector<std::filesystem::path>& source_paths) {
  for (const auto& source_path : source_paths) {
    if (same_or_inside(path, source_path.parent_path())) {
      throw std::invalid_argument(std::string(option_name) + " must not be inside source DB dir: " +
                                  path.string() + " (use --allow-unsafe-output to override)");
    }
  }
}

void validate_output_paths(
  const verify_options& options, const std::vector<std::filesystem::path>& source_paths) {
  if (options.allow_unsafe_output) {
    return;
  }

  reject_if_under_source_dirs(options.output_dir, "--output-dir", source_paths);
  if (options.snapshot_first) {
    reject_if_under_source_dirs(effective_snapshot_dir(options), "--snapshot-dir", source_paths);
  }
  if (options.key_cache_path) {
    reject_if_under_source_dirs(*options.key_cache_path, "--key-cache", source_paths);
  }
  if (options.cleanup_report_path) {
    reject_if_under_source_dirs(*options.cleanup_report_path, "--cleanup-report", source_paths);
  }
  if (options.plan_json_path) {
    reject_if_under_source_dirs(*options.plan_json_path, "--plan-json", source_paths);
  }
}

std::string snapshot_prefix(std::size_t index) {
  std::ostringstream output;
  output << std::setw(4) << std::setfill('0') << (index + 1) << '_';
  return output.str();
}

std::vector<database_target> make_database_targets(
  const verify_options& options, const std::vector<std::filesystem::path>& source_paths) {
  std::vector<database_target> targets;
  targets.reserve(source_paths.size());

  if (!options.snapshot_first) {
    for (const auto& source_path : source_paths) {
      targets.push_back({.source_path = source_path, .working_path = source_path});
    }
    return targets;
  }

  const auto snapshot_root = effective_snapshot_dir(options);
  for (std::size_t index = 0; index < source_paths.size(); ++index) {
    const auto& source_path = source_paths[index];
    targets.push_back({.source_path = source_path,
      .working_path = snapshot_root / (snapshot_prefix(index) + source_path.filename().string())});
  }
  return targets;
}

std::vector<std::filesystem::path> working_paths(const std::vector<database_target>& targets) {
  std::vector<std::filesystem::path> paths;
  paths.reserve(targets.size());
  for (const auto& target : targets) {
    paths.push_back(target.working_path);
  }
  return paths;
}

std::filesystem::path sidecar_path(const std::filesystem::path& db_path, std::string_view suffix) {
  return std::filesystem::path(db_path.string() + std::string(suffix));
}

bool copy_if_exists(const std::filesystem::path& source, const std::filesystem::path& destination) {
  if (!std::filesystem::exists(source)) {
    return false;
  }
  std::filesystem::copy_file(
    source, destination, std::filesystem::copy_options::overwrite_existing);
  return true;
}

std::vector<generated_artifact> create_snapshots(
  const std::vector<database_target>& targets, int copy_delay_ms) {
  std::vector<generated_artifact> artifacts;
  for (const auto& target : targets) {
    if (!target.working_path.parent_path().empty()) {
      std::filesystem::create_directories(target.working_path.parent_path());
    }
    std::filesystem::copy_file(
      target.source_path, target.working_path, std::filesystem::copy_options::overwrite_existing);
    artifacts.push_back({.kind = "snapshot_db", .path = target.working_path, .sensitive = true});

    const auto wal_snapshot = sidecar_path(target.working_path, "-wal");
    if (copy_if_exists(sidecar_path(target.source_path, "-wal"), wal_snapshot)) {
      artifacts.push_back({.kind = "snapshot_wal", .path = wal_snapshot, .sensitive = true});
    }

    const auto shm_snapshot = sidecar_path(target.working_path, "-shm");
    if (copy_if_exists(sidecar_path(target.source_path, "-shm"), shm_snapshot)) {
      artifacts.push_back({.kind = "snapshot_shm", .path = shm_snapshot, .sensitive = true});
    }

    if (copy_delay_ms > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(copy_delay_ms));
    }
  }
  return artifacts;
}

void print_explain_risk(const verify_options& options) {
  std::cout
    << "risk explanation:\n"
    << "  - verifies database keys by reading encrypted DB page salts\n"
    << "  - may scan Weixin.exe/WeChat.exe memory unless cache covers all DBs or --no-scan is set\n"
    << "  - writes plaintext sqlite files to: " << options.output_dir.string() << '\n'
    << "  - does not modify source databases\n"
    << "  - does not write keys to audit logs\n";
  if (options.snapshot_first) {
    std::cout << "  - snapshot-first copies DB/WAL/SHM to: "
              << effective_snapshot_dir(options).string() << " before offline processing\n";
  }
  if (options.key_cache_path) {
    std::cout << "  - key cache path: " << options.key_cache_path->string()
              << " (sensitive; use only on trusted local storage)\n";
  }
}

void print_dry_run_plan(
  const verify_options& options, const std::vector<database_target>& targets) {
  std::cout << "dry-run plan:\n";
  std::cout << "  db files: " << targets.size() << '\n';
  if (options.snapshot_first) {
    std::cout << "  snapshot dir: " << effective_snapshot_dir(options).string() << '\n';
  }
  for (const auto& target : targets) {
    std::cout << "    read: " << target.source_path.string() << '\n';
    if (options.snapshot_first) {
      std::cout << "    snapshot: " << target.working_path.string() << '\n';
      std::cout << "    snapshot sidecars: " << sidecar_path(target.working_path, "-wal").string()
                << ", " << sidecar_path(target.working_path, "-shm").string() << '\n';
    }
    std::cout
      << "    write: "
      << (options.output_dir / (target.source_path.filename().string() + ".sqlite")).string()
      << '\n';
  }
  if (options.key_cache_path) {
    std::cout << "  key cache: " << options.key_cache_path->string() << '\n';
    std::cout << "  process memory scan: "
              << (options.no_scan ? "disabled" : "only if cache validation misses") << '\n';
  }
  else {
    std::cout << "  process memory scan: enabled\n";
  }
  if (options.audit_log_path) {
    std::cout << "  audit log: " << options.audit_log_path->string() << '\n';
  }
  if (options.cleanup_report_path) {
    std::cout << "  cleanup report: " << options.cleanup_report_path->string() << '\n';
  }
  if (options.plan_json_path) {
    std::cout << "  plan json: " << options.plan_json_path->string() << '\n';
  }
  if (!options.db_name_filters.empty()) {
    std::cout << "  db name filters:";
    for (const auto& name : options.db_name_filters) {
      std::cout << ' ' << name;
    }
    std::cout << '\n';
  }
  if (options.max_dbs) {
    std::cout << "  max dbs: " << *options.max_dbs << '\n';
  }
  if (options.copy_delay_ms > 0) {
    std::cout << "  snapshot copy delay: " << options.copy_delay_ms << " ms\n";
  }
}

std::uintmax_t file_size_or_zero(const std::filesystem::path& path) {
  std::error_code error;
  const auto size = std::filesystem::file_size(path, error);
  return error ? 0 : size;
}

std::string current_epoch_seconds() {
  const auto now = std::chrono::system_clock::now();
  return std::to_string(std::chrono::system_clock::to_time_t(now));
}

bool restrict_file_to_owner(const std::filesystem::path& path) {
  std::error_code error;
  std::filesystem::permissions(path,
    std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
    std::filesystem::perm_options::replace,
    error);
  return !error;
}

void write_cleanup_report(
  const std::filesystem::path& path, const std::vector<generated_artifact>& artifacts) {
  if (!path.parent_path().empty()) {
    std::filesystem::create_directories(path.parent_path());
  }

  std::ofstream output(path, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write cleanup report: " + path.string());
  }

  output << "# ksana cleanup report\n\n";
  output << "Generated files that may contain sensitive data:\n\n";
  if (artifacts.empty()) {
    output << "- No generated files were recorded.\n";
    return;
  }

  for (const auto& artifact : artifacts) {
    output << "- `" << artifact.kind << "`: `" << artifact.path.string() << "`";
    if (std::filesystem::exists(artifact.path)) {
      output << " (" << file_size_or_zero(artifact.path) << " bytes)";
    }
    output << (artifact.sensitive ? " [sensitive]" : " [non-sensitive]") << '\n';
  }

  output << "\nReview the list before deleting anything. Key cache files contain raw database keys "
            "when explicitly created with --save-key-cache.\n";
}

void write_plan_json(const std::filesystem::path& path,
  const verify_options& options,
  const std::vector<database_target>& targets) {
  if (!path.parent_path().empty()) {
    std::filesystem::create_directories(path.parent_path());
  }

  std::ofstream output(path, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write plan json: " + path.string());
  }

  output << "{\n";
  output << "  \"dry_run\": " << (options.dry_run ? "true" : "false") << ",\n";
  output << "  \"snapshot_first\": " << (options.snapshot_first ? "true" : "false") << ",\n";
  output << "  \"no_scan\": " << (options.no_scan ? "true" : "false") << ",\n";
  output << "  \"copy_delay_ms\": " << options.copy_delay_ms << ",\n";
  if (options.max_dbs) {
    output << "  \"max_dbs\": " << *options.max_dbs << ",\n";
  }
  else {
    output << "  \"max_dbs\": null,\n";
  }
  output << "  \"process_memory_scan\": \""
         << (options.no_scan ? "disabled"
                             : (options.key_cache_path ? "only_if_cache_misses" : "enabled"))
         << "\",\n";
  output << "  \"output_dir\": \"" << json_escape(options.output_dir.string()) << "\",\n";
  output << "  \"db_name_filters\": [";
  for (std::size_t index = 0; index < options.db_name_filters.size(); ++index) {
    output << (index == 0 ? "" : ", ") << '"' << json_escape(options.db_name_filters[index]) << '"';
  }
  output << "],\n";
  if (options.key_cache_path) {
    output << "  \"key_cache\": \"" << json_escape(options.key_cache_path->string()) << "\",\n";
  }
  else {
    output << "  \"key_cache\": null,\n";
  }
  output << "  \"databases\": [\n";
  for (std::size_t index = 0; index < targets.size(); ++index) {
    const auto& target = targets[index];
    output << "    {\n";
    output << "      \"source\": \"" << json_escape(target.source_path.string()) << "\",\n";
    output << "      \"working\": \"" << json_escape(target.working_path.string()) << "\",\n";
    output
      << "      \"output\": \""
      << json_escape(
           (options.output_dir / (target.source_path.filename().string() + ".sqlite")).string())
      << "\",\n";
    output << "      \"snapshot_wal\": \""
           << json_escape(sidecar_path(target.working_path, "-wal").string()) << "\",\n";
    output << "      \"snapshot_shm\": \""
           << json_escape(sidecar_path(target.working_path, "-shm").string()) << "\"\n";
    output << "    }" << (index + 1 == targets.size() ? "\n" : ",\n");
  }
  output << "  ]\n";
  output << "}\n";
}

std::vector<cached_key_entry> load_key_cache(const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input) {
    return {};
  }

  std::vector<cached_key_entry> entries;
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream parts(line);
    std::string salt_hex;
    std::string key_hex;
    parts >> salt_hex >> key_hex;
    const auto salt = ksana::salt_type::from_hex(salt_hex);
    const auto key = ksana::key_type::from_hex(key_hex);
    if (!salt || !key) {
      continue;
    }
    entries.push_back({.salt = *salt, .key = *key});
  }
  return entries;
}

cached_key_result validate_cached_keys(const std::vector<std::filesystem::path>& db_paths,
  const std::vector<cached_key_entry>& entries) {
  cached_key_result result;

  for (const auto& db_path : db_paths) {
    ksana::salt_type db_salt;
    try {
      db_salt = ksana::core::read_database_salt(db_path);
    }
    catch (const std::exception&) {
      continue;
    }

    for (const auto& entry : entries) {
      if (entry.salt != db_salt) {
        continue;
      }
      try {
        if (!ksana::core::validate_key(db_path, entry.key)) {
          continue;
        }

        ksana::key_candidate candidate;
        candidate.enc_key = entry.key;
        candidate.salt = entry.salt;
        result.candidates.push_back(candidate);
        result.covered_paths.insert(db_path);
        break;
      }
      catch (const std::exception&) {
      }
    }
  }

  return result;
}

std::vector<std::filesystem::path> missing_paths(const std::vector<std::filesystem::path>& db_paths,
  const std::set<std::filesystem::path>& covered_paths) {
  std::vector<std::filesystem::path> missing;
  for (const auto& db_path : db_paths) {
    if (covered_paths.find(db_path) == covered_paths.end()) {
      missing.push_back(db_path);
    }
  }
  return missing;
}

void save_key_cache(const std::filesystem::path& path,
  const std::vector<std::filesystem::path>& db_paths,
  const std::vector<ksana::key_candidate>& candidates) {
  std::map<std::string, std::string> cache_entries;

  const auto existing_entries = load_key_cache(path);
  for (const auto& entry : existing_entries) {
    cache_entries[entry.salt.to_hex()] = entry.key.to_hex();
  }

  for (const auto& db_path : db_paths) {
    ksana::salt_type salt;
    try {
      salt = ksana::core::read_database_salt(db_path);
    }
    catch (const std::exception&) {
      continue;
    }

    for (const auto& candidate : candidates) {
      try {
        if (ksana::core::validate_key(db_path, candidate)) {
          cache_entries[salt.to_hex()] = candidate.enc_key.to_hex();
          break;
        }
      }
      catch (const std::exception&) {
      }
    }
  }

  if (!path.parent_path().empty()) {
    std::filesystem::create_directories(path.parent_path());
  }
  std::ofstream output(path, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write key cache: " + path.string());
  }
  output << "# ksana key cache v1\n";
  output << "# sensitive: stores database raw keys by salt; keep on trusted local storage only\n";
  output << "# saved_at_epoch: " << current_epoch_seconds() << '\n';
  output << "# source_db_count: " << db_paths.size() << '\n';
  output << "# format: <salt_hex> <key_hex>\n";
  for (const auto& [salt_hex, key_hex] : cache_entries) {
    output << salt_hex << ' ' << key_hex << '\n';
  }
  output.close();
  if (!restrict_file_to_owner(path)) {
    std::cerr << "warning: failed to restrict key cache permissions: " << path.string() << '\n';
  }
}

std::vector<ksana::key_candidate> load_or_scan_candidates(const verify_options& options,
  const std::vector<std::filesystem::path>& db_paths,
  const audit_log& audit) {
  std::vector<ksana::key_candidate> candidates;
  std::set<std::filesystem::path> covered_paths;

  if (options.key_cache_path) {
    const auto entries = load_key_cache(*options.key_cache_path);
    audit.write("key_cache_loaded",
      "load_key_cache",
      options.key_cache_path->string(),
      "success",
      "cache entries are validated against DB salts before use",
      {},
      entries.size(),
      true);
    const auto cached = validate_cached_keys(db_paths, entries);
    candidates.insert(candidates.end(), cached.candidates.begin(), cached.candidates.end());
    covered_paths.insert(cached.covered_paths.begin(), cached.covered_paths.end());
    std::cout << "cached verified candidates: " << cached.candidates.size() << '\n';
  }

  const auto missing = missing_paths(db_paths, covered_paths);
  if (missing.empty()) {
    std::cout << "process memory scan: skipped (key cache covers all db files)\n";
    audit.write("key_scan_skipped",
      "scan_process_memory",
      "Weixin.exe;WeChat.exe",
      "skipped",
      "key cache covers all db files",
      {},
      0,
      true);
    return candidates;
  }

  if (options.no_scan) {
    std::cout << "process memory scan: disabled (--no-scan; cache misses " << missing.size()
              << " db file(s))\n";
    audit.write("key_scan_skipped",
      "scan_process_memory",
      "Weixin.exe;WeChat.exe",
      "failed",
      "--no-scan set and key cache did not cover all db files",
      {},
      missing.size(),
      true);
    return candidates;
  }

  std::cout << "process memory scan: scanning for " << missing.size() << " db file(s)\n";
  audit.write("key_scan_started",
    "scan_process_memory",
    "Weixin.exe;WeChat.exe;WeChatAppEx.exe",
    "started",
    {},
    {},
    missing.size(),
    true);

  const auto scanned = ksana::core::find_keys_for_databases(missing);
  candidates.insert(candidates.end(), scanned.begin(), scanned.end());

  audit.write("key_scan_finished",
    "scan_process_memory",
    "Weixin.exe;WeChat.exe;WeChatAppEx.exe",
    "success",
    "verified candidate count only; raw keys are not logged",
    {},
    scanned.size(),
    true);
  return candidates;
}

} // namespace

int main(int argc, char** argv) {
  try {
    const auto options = parse_options(argc, argv);
    const audit_log audit(options.audit_log_path);

    if (options.clear_key_cache && options.key_cache_path) {
      const auto removed = std::filesystem::remove(*options.key_cache_path);
      std::cout << "key cache " << (removed ? "removed: " : "not found: ")
                << options.key_cache_path->string() << '\n';
      return 0;
    }

    const auto source_db_paths = collect_db_paths(options);
    validate_output_paths(options, source_db_paths);
    const auto targets = make_database_targets(options, source_db_paths);
    std::vector<generated_artifact> artifacts;

    if (options.explain_risk) {
      print_explain_risk(options);
    }

    if (targets.empty()) {
      std::cerr << "no db files found\n";
      print_usage();
      return 1;
    }

    std::cout << "db files: " << targets.size() << '\n';
    for (const auto& target : targets) {
      std::cout << "  " << target.source_path.string() << '\n';
      if (options.snapshot_first) {
        std::cout << "    snapshot -> " << target.working_path.string() << '\n';
      }
      audit.write("database_selected",
        "select_database",
        target.source_path.string(),
        "success",
        {},
        {},
        0,
        true);
    }

    if (options.plan_json_path) {
      write_plan_json(*options.plan_json_path, options, targets);
      std::cout << "plan json: " << options.plan_json_path->string() << '\n';
    }

    if (options.dry_run) {
      print_dry_run_plan(options, targets);
      audit.write("dry_run",
        "plan_sensitive_operations",
        options.output_dir.string(),
        "success",
        {},
        {},
        0,
        true);
      return 0;
    }

    if (options.snapshot_first) {
      auto snapshot_artifacts = create_snapshots(targets, options.copy_delay_ms);
      artifacts.insert(artifacts.end(), snapshot_artifacts.begin(), snapshot_artifacts.end());
    }

    const auto db_paths = working_paths(targets);
    auto candidates = load_or_scan_candidates(options, db_paths, audit);
    std::cout << "verified candidates: " << candidates.size() << '\n';

    if (candidates.empty()) {
      std::cout.flush();
      std::cerr << "no verified key candidates found\n";
      if (options.cleanup_report_path) {
        write_cleanup_report(*options.cleanup_report_path, artifacts);
      }
      return 1;
    }

    if (options.save_key_cache && options.key_cache_path) {
      save_key_cache(*options.key_cache_path, db_paths, candidates);
      artifacts.push_back(
        {.kind = "key_cache", .path = *options.key_cache_path, .sensitive = true});
      audit.write("key_cache_saved",
        "save_key_cache",
        options.key_cache_path->string(),
        "success",
        "sensitive key cache written by explicit user option",
        {},
        candidates.size(),
        true);
    }

    std::filesystem::create_directories(options.output_dir);
    std::size_t decrypted_count = 0;
    std::set<std::filesystem::path> decrypted_paths;

    for (const auto& target : targets) {
      for (const auto& candidate : candidates) {
        if (!ksana::core::validate_key(target.working_path, candidate)) {
          continue;
        }

        const auto output_path =
          options.output_dir / (target.source_path.filename().string() + ".sqlite");
        const auto wal_result =
          ksana::core::decrypt_database_with_wal(target.working_path, output_path, candidate);
        std::cout << "decrypted " << target.source_path.filename().string() << " -> "
                  << output_path.string();
        if (wal_result.wal_found) {
          if (wal_result.wal_applied) {
            std::cout << " (wal frames: " << wal_result.frames_applied
                      << ", transactions: " << wal_result.transactions_applied << ')';
          }
          else if (wal_result.wal_rolled_back) {
            std::cout << " (wal skipped: quick_check failed after merge)";
          }
          else if (wal_result.wal_skipped) {
            std::cout << " (wal skipped: validation failed)";
          }
          else {
            std::cout << " (wal found: no committed frames applied)";
          }
        }
        std::cout << '\n';
        audit.write("database_decrypted",
          "decrypt_database",
          target.source_path.string(),
          "success",
          wal_result.wal_skipped ? "wal skipped" : "",
          output_path.string(),
          std::filesystem::file_size(output_path),
          true);
        artifacts.push_back({.kind = "decrypted_sqlite", .path = output_path, .sensitive = true});
        ++decrypted_count;
        decrypted_paths.insert(target.source_path);
        break;
      }
    }

    std::cout << "decrypted count: " << decrypted_count << '\n';
    if (options.audit_log_path) {
      artifacts.push_back(
        {.kind = "audit_log", .path = *options.audit_log_path, .sensitive = true});
    }
    if (options.cleanup_report_path) {
      write_cleanup_report(*options.cleanup_report_path, artifacts);
      std::cout << "cleanup report: " << options.cleanup_report_path->string() << '\n';
    }
    return decrypted_paths.size() == targets.size() ? 0 : 1;
  }
  catch (const std::exception& error) {
    std::cerr << "verify_dbs failed: " << error.what() << '\n';
    print_usage();
    return 1;
  }
}
