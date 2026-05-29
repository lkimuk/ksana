#include <ksana/ksana.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct verify_options {
  bool all_mode = false;
  bool allow_unsafe_output = false;
  bool dry_run = false;
  bool explain_risk = false;
  bool no_scan = false;
  bool require_confirm = false;
  bool confirmed = false;
  bool save_key_cache = false;
  bool clear_key_cache = false;
  bool snapshot_first = false;
  int copy_delay_ms = 0;
  std::optional<std::size_t> copy_rate_limit_mib;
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

enum class artifact_sensitivity {
  medium,
  medium_high,
  high,
  critical,
};

enum class process_memory_scan_mode {
  disabled,
  only_if_cache_misses,
  enabled,
};

struct generated_artifact {
  std::string kind;
  std::filesystem::path path;
  artifact_sensitivity sensitivity = artifact_sensitivity::high;
};

struct decryption_summary {
  std::size_t decrypted_count = 0;
  std::set<std::filesystem::path> decrypted_sources;

  [[nodiscard]] bool includes_all(std::size_t target_count) const noexcept {
    return decrypted_sources.size() == target_count;
  }
};

struct planned_database {
  std::filesystem::path source;
  std::filesystem::path working;
  std::filesystem::path output;
  std::filesystem::path snapshot_wal;
  std::filesystem::path snapshot_shm;
};

struct verification_plan {
  bool dry_run = false;
  bool require_confirm = false;
  bool confirmed = false;
  bool snapshot_first = false;
  bool no_scan = false;
  int copy_delay_ms = 0;
  std::optional<std::size_t> copy_rate_limit_mib;
  std::optional<std::size_t> max_dbs;
  process_memory_scan_mode process_scan_mode = process_memory_scan_mode::enabled;
  std::filesystem::path output_dir;
  std::optional<std::filesystem::path> snapshot_dir;
  std::optional<std::filesystem::path> key_cache_path;
  std::optional<std::filesystem::path> audit_log_path;
  std::optional<std::filesystem::path> cleanup_report_path;
  std::optional<std::filesystem::path> plan_json_path;
  std::vector<std::string> db_name_filters;
  std::vector<planned_database> databases;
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

std::string current_epoch_seconds() {
  const auto now = std::chrono::system_clock::now();
  return std::to_string(std::chrono::system_clock::to_time_t(now));
}

std::string_view sensitivity_name(artifact_sensitivity sensitivity) {
  switch (sensitivity) {
  case artifact_sensitivity::medium:
    return "medium";
  case artifact_sensitivity::medium_high:
    return "medium-high";
  case artifact_sensitivity::high:
    return "high";
  case artifact_sensitivity::critical:
    return "critical";
  }
  return "high";
}

process_memory_scan_mode effective_process_memory_scan_mode(const verify_options& options) {
  if (options.no_scan) {
    return process_memory_scan_mode::disabled;
  }
  return options.key_cache_path ? process_memory_scan_mode::only_if_cache_misses
                                : process_memory_scan_mode::enabled;
}

std::string_view process_memory_scan_policy(process_memory_scan_mode mode) {
  switch (mode) {
  case process_memory_scan_mode::disabled:
    return "disabled";
  case process_memory_scan_mode::only_if_cache_misses:
    return "only_if_cache_misses";
  case process_memory_scan_mode::enabled:
    return "enabled";
  }
  return "enabled";
}

std::string_view process_memory_scan_description(process_memory_scan_mode mode) {
  switch (mode) {
  case process_memory_scan_mode::disabled:
    return "disabled";
  case process_memory_scan_mode::only_if_cache_misses:
    return "only if cache validation misses";
  case process_memory_scan_mode::enabled:
    return "enabled";
  }
  return "enabled";
}

void record_artifact(std::vector<generated_artifact>& artifacts,
  std::string kind,
  std::filesystem::path path,
  artifact_sensitivity sensitivity) {
  artifacts.push_back(
    {.kind = std::move(kind), .path = std::move(path), .sensitivity = sensitivity});
}

class audit_log {
public:
  audit_log() = default;

  explicit audit_log(std::optional<std::filesystem::path> path)
      : path_(std::move(path)), run_id_(current_epoch_seconds()) {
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

    log << "{\"schema_version\":1,\"tool\":\"verify_dbs\",\"run_id\":\"" << json_escape(run_id_)
        << "\",\"timestamp_epoch\":" << current_epoch_seconds() << ",\"event\":\""
        << json_escape(event) << "\",\"operation\":\"" << json_escape(operation)
        << "\",\"target\":\"" << json_escape(target) << "\",\"result\":\"" << json_escape(result)
        << "\",\"reason\":\"" << json_escape(reason) << "\",\"output\":\"" << json_escape(output)
        << "\",\"bytes\":" << bytes << ",\"sensitive\":" << (sensitive ? "true" : "false") << "}\n";
  }

private:
  std::optional<std::filesystem::path> path_;
  std::string run_id_;
};

void print_usage() {
  std::cerr << "usage: verify_dbs [--all] [--dry-run] [--explain-risk] [--audit-log <path>]\n"
               "                  [--key-cache <path>] [--save-key-cache] [--no-scan]\n"
               "                  [--clear-key-cache]\n"
               "                  [--snapshot-first] [--snapshot-dir <path>]\n"
               "                  [--cleanup-report <path>]\n"
               "                  [--plan-json <path>]\n"
               "                  [--allow-unsafe-output]\n"
               "                  [--require-confirm] [--confirm]\n"
               "                  [--db-name <filename>] [--max-dbs <count>]\n"
               "                  [--copy-delay-ms <milliseconds>] [--copy-rate-limit-mib "
               "<mib-per-second>]\n"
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
    else if (arg == "--require-confirm") {
      options.require_confirm = true;
    }
    else if (arg == "--confirm") {
      options.confirmed = true;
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
    else if (arg == "--copy-rate-limit-mib") {
      const auto value = require_number(arg);
      if (value == 0) {
        throw std::invalid_argument("--copy-rate-limit-mib must be greater than 0");
      }
      options.copy_rate_limit_mib = value;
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

std::filesystem::path decrypted_output_path(
  const verify_options& options, const database_target& target) {
  return options.output_dir / (target.source_path.filename().string() + ".sqlite");
}

verification_plan make_verification_plan(
  const verify_options& options, const std::vector<database_target>& targets) {
  verification_plan plan{
    .dry_run = options.dry_run,
    .require_confirm = options.require_confirm,
    .confirmed = options.confirmed,
    .snapshot_first = options.snapshot_first,
    .no_scan = options.no_scan,
    .copy_delay_ms = options.copy_delay_ms,
    .copy_rate_limit_mib = options.copy_rate_limit_mib,
    .max_dbs = options.max_dbs,
    .process_scan_mode = effective_process_memory_scan_mode(options),
    .output_dir = options.output_dir,
    .snapshot_dir = options.snapshot_first
                      ? std::optional<std::filesystem::path>(effective_snapshot_dir(options))
                      : std::nullopt,
    .key_cache_path = options.key_cache_path,
    .audit_log_path = options.audit_log_path,
    .cleanup_report_path = options.cleanup_report_path,
    .plan_json_path = options.plan_json_path,
    .db_name_filters = options.db_name_filters,
  };

  plan.databases.reserve(targets.size());
  for (const auto& target : targets) {
    plan.databases.push_back({.source = target.source_path,
      .working = target.working_path,
      .output = decrypted_output_path(options, target),
      .snapshot_wal = ksana::core::database_sidecar_path(target.working_path, "-wal"),
      .snapshot_shm = ksana::core::database_sidecar_path(target.working_path, "-shm")});
  }
  return plan;
}

ksana::core::database_snapshot_copy_options make_snapshot_copy_options(
  const verify_options& options) {
  return {.delay_after_database_ms = options.copy_delay_ms,
    .rate_limit_mib = options.copy_rate_limit_mib};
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

  const auto snapshot_targets =
    ksana::core::make_database_snapshot_targets(source_paths, effective_snapshot_dir(options));
  for (const auto& snapshot_target : snapshot_targets) {
    const auto& source_path = snapshot_target.source_path;
    targets.push_back({.source_path = source_path, .working_path = snapshot_target.snapshot_path});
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

std::vector<generated_artifact> create_snapshots(const std::vector<database_target>& targets,
  const ksana::core::database_snapshot_copy_options& options) {
  std::vector<ksana::core::database_snapshot_target> snapshot_targets;
  snapshot_targets.reserve(targets.size());
  for (const auto& target : targets) {
    snapshot_targets.push_back(
      {.source_path = target.source_path, .snapshot_path = target.working_path});
  }

  std::vector<generated_artifact> artifacts;
  for (const auto& artifact : ksana::core::create_database_snapshots(snapshot_targets, options)) {
    switch (artifact.type) {
    case ksana::core::database_snapshot_artifact_type::database:
      record_artifact(artifacts, "snapshot_db", artifact.path, artifact_sensitivity::medium_high);
      break;
    case ksana::core::database_snapshot_artifact_type::wal:
      record_artifact(artifacts, "snapshot_wal", artifact.path, artifact_sensitivity::high);
      break;
    case ksana::core::database_snapshot_artifact_type::shm:
      record_artifact(artifacts, "snapshot_shm", artifact.path, artifact_sensitivity::medium);
      break;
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

void print_dry_run_plan(const verification_plan& plan) {
  std::cout << "dry-run plan:\n";
  std::cout << "  db files: " << plan.databases.size() << '\n';
  if (plan.snapshot_first && plan.snapshot_dir) {
    std::cout << "  snapshot dir: " << plan.snapshot_dir->string() << '\n';
  }
  for (const auto& database : plan.databases) {
    std::cout << "    read: " << database.source.string() << '\n';
    if (plan.snapshot_first) {
      std::cout << "    snapshot: " << database.working.string() << '\n';
      std::cout << "    snapshot sidecars: " << database.snapshot_wal.string() << ", "
                << database.snapshot_shm.string() << '\n';
    }
    std::cout << "    write: " << database.output.string() << '\n';
  }
  if (plan.key_cache_path) {
    std::cout << "  key cache: " << plan.key_cache_path->string() << '\n';
  }
  std::cout << "  process memory scan: " << process_memory_scan_description(plan.process_scan_mode)
            << '\n';
  if (plan.audit_log_path) {
    std::cout << "  audit log: " << plan.audit_log_path->string() << '\n';
  }
  if (plan.cleanup_report_path) {
    std::cout << "  cleanup report: " << plan.cleanup_report_path->string() << '\n';
  }
  if (plan.plan_json_path) {
    std::cout << "  plan json: " << plan.plan_json_path->string() << '\n';
  }
  if (!plan.db_name_filters.empty()) {
    std::cout << "  db name filters:";
    for (const auto& name : plan.db_name_filters) {
      std::cout << ' ' << name;
    }
    std::cout << '\n';
  }
  if (plan.max_dbs) {
    std::cout << "  max dbs: " << *plan.max_dbs << '\n';
  }
  if (plan.copy_delay_ms > 0) {
    std::cout << "  snapshot copy delay: " << plan.copy_delay_ms << " ms\n";
  }
  if (plan.copy_rate_limit_mib) {
    std::cout << "  snapshot copy rate limit: " << *plan.copy_rate_limit_mib << " MiB/s\n";
  }
  if (plan.require_confirm) {
    std::cout << "  confirmation: " << (plan.confirmed ? "confirmed" : "required") << '\n';
  }
}

std::uintmax_t file_size_or_zero(const std::filesystem::path& path) {
  std::error_code error;
  const auto size = std::filesystem::file_size(path, error);
  return error ? 0 : size;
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
    output << " [sensitive] [level: " << sensitivity_name(artifact.sensitivity) << "]\n";
  }

  output << "\nReview the list before deleting anything. Key cache files contain database key "
            "material when explicitly created with --save-key-cache; Windows builds protect it "
            "with the current user's DPAPI profile.\n";
}

void write_cleanup_report_if_requested(
  const verify_options& options, const std::vector<generated_artifact>& artifacts) {
  if (options.cleanup_report_path) {
    write_cleanup_report(*options.cleanup_report_path, artifacts);
  }
}

void write_final_cleanup_report_if_requested(
  const verify_options& options, const std::vector<generated_artifact>& artifacts) {
  if (!options.cleanup_report_path) {
    return;
  }
  write_cleanup_report(*options.cleanup_report_path, artifacts);
  std::cout << "cleanup report: " << options.cleanup_report_path->string() << '\n';
}

void write_plan_json(const std::filesystem::path& path, const verification_plan& plan) {
  if (!path.parent_path().empty()) {
    std::filesystem::create_directories(path.parent_path());
  }

  std::ofstream output(path, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write plan json: " + path.string());
  }

  output << "{\n";
  output << "  \"dry_run\": " << (plan.dry_run ? "true" : "false") << ",\n";
  output << "  \"require_confirm\": " << (plan.require_confirm ? "true" : "false") << ",\n";
  output << "  \"confirmed\": " << (plan.confirmed ? "true" : "false") << ",\n";
  output << "  \"snapshot_first\": " << (plan.snapshot_first ? "true" : "false") << ",\n";
  output << "  \"no_scan\": " << (plan.no_scan ? "true" : "false") << ",\n";
  output << "  \"copy_delay_ms\": " << plan.copy_delay_ms << ",\n";
  if (plan.copy_rate_limit_mib) {
    output << "  \"copy_rate_limit_mib\": " << *plan.copy_rate_limit_mib << ",\n";
  }
  else {
    output << "  \"copy_rate_limit_mib\": null,\n";
  }
  if (plan.max_dbs) {
    output << "  \"max_dbs\": " << *plan.max_dbs << ",\n";
  }
  else {
    output << "  \"max_dbs\": null,\n";
  }
  output << "  \"process_memory_scan\": \"" << process_memory_scan_policy(plan.process_scan_mode)
         << "\",\n";
  output << "  \"output_dir\": \"" << json_escape(plan.output_dir.string()) << "\",\n";
  output << "  \"db_name_filters\": [";
  for (std::size_t index = 0; index < plan.db_name_filters.size(); ++index) {
    output << (index == 0 ? "" : ", ") << '"' << json_escape(plan.db_name_filters[index]) << '"';
  }
  output << "],\n";
  if (plan.key_cache_path) {
    output << "  \"key_cache\": \"" << json_escape(plan.key_cache_path->string()) << "\",\n";
  }
  else {
    output << "  \"key_cache\": null,\n";
  }
  output << "  \"databases\": [\n";
  for (std::size_t index = 0; index < plan.databases.size(); ++index) {
    const auto& database = plan.databases[index];
    output << "    {\n";
    output << "      \"source\": \"" << json_escape(database.source.string()) << "\",\n";
    output << "      \"working\": \"" << json_escape(database.working.string()) << "\",\n";
    output << "      \"output\": \"" << json_escape(database.output.string()) << "\",\n";
    output << "      \"snapshot_wal\": \"" << json_escape(database.snapshot_wal.string())
           << "\",\n";
    output << "      \"snapshot_shm\": \"" << json_escape(database.snapshot_shm.string()) << "\"\n";
    output << "    }" << (index + 1 == plan.databases.size() ? "\n" : ",\n");
  }
  output << "  ]\n";
  output << "}\n";
}

std::vector<ksana::key_candidate> load_or_scan_candidates(const verify_options& options,
  const std::vector<std::filesystem::path>& db_paths,
  const audit_log& audit) {
  std::vector<ksana::key_candidate> candidates;
  std::set<std::filesystem::path> covered_paths;

  if (options.key_cache_path) {
    const ksana::core::key_cache_store key_cache(*options.key_cache_path);
    const auto entries = key_cache.load();
    audit.write("key_cache_loaded",
      "load_key_cache",
      key_cache.path().string(),
      "success",
      "cache entries are validated against DB salts before use",
      {},
      entries.size(),
      true);
    const auto cached = ksana::core::validate_cached_keys(db_paths, entries);
    candidates.insert(candidates.end(), cached.candidates.begin(), cached.candidates.end());
    covered_paths.insert(cached.covered_paths.begin(), cached.covered_paths.end());
    std::cout << "cached verified candidates: " << cached.candidates.size() << '\n';
  }

  const auto missing = ksana::core::database_paths_missing_cached_keys(db_paths, covered_paths);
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

void report_selected_databases(const verify_options& options,
  const std::vector<database_target>& targets,
  const audit_log& audit) {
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
}

std::optional<int> handle_pre_execution_gate(const verify_options& options,
  const std::vector<database_target>& targets,
  const audit_log& audit,
  std::vector<generated_artifact>& artifacts) {
  const auto plan = make_verification_plan(options, targets);

  if (options.plan_json_path) {
    write_plan_json(*options.plan_json_path, plan);
    record_artifact(artifacts, "plan_json", *options.plan_json_path, artifact_sensitivity::medium);
    std::cout << "plan json: " << options.plan_json_path->string() << '\n';
  }

  if (options.dry_run) {
    print_dry_run_plan(plan);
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

  if (!options.require_confirm || options.confirmed) {
    return std::nullopt;
  }

  if (!options.plan_json_path) {
    print_dry_run_plan(plan);
  }
  std::cout << "confirmation required: rerun with --confirm after reviewing the plan";
  if (options.plan_json_path) {
    std::cout << " at " << options.plan_json_path->string();
  }
  else {
    std::cout << " above";
  }
  std::cout << '\n';
  audit.write("confirmation_required",
    "require_user_confirmation",
    options.output_dir.string(),
    "skipped",
    "rerun with --confirm after reviewing the plan",
    {},
    0,
    true);
  write_cleanup_report_if_requested(options, artifacts);
  return 2;
}

void save_key_cache_if_requested(const verify_options& options,
  const std::vector<std::filesystem::path>& db_paths,
  const std::vector<ksana::key_candidate>& candidates,
  const audit_log& audit,
  std::vector<generated_artifact>& artifacts) {
  if (!options.save_key_cache || !options.key_cache_path) {
    return;
  }

  ksana::core::key_cache_store(*options.key_cache_path).save(db_paths, candidates);
  record_artifact(artifacts, "key_cache", *options.key_cache_path, artifact_sensitivity::critical);
  audit.write("key_cache_saved",
    "save_key_cache",
    options.key_cache_path->string(),
    "success",
    "sensitive key cache written by explicit user option",
    {},
    candidates.size(),
    true);
}

void record_audit_log_artifact_if_requested(
  const verify_options& options, std::vector<generated_artifact>& artifacts) {
  if (options.audit_log_path) {
    record_artifact(artifacts, "audit_log", *options.audit_log_path, artifact_sensitivity::medium);
  }
}

void print_wal_merge_summary(
  std::ostream& output, const ksana::core::database_wal_merge_result& result) {
  if (!result.wal_found) {
    return;
  }

  if (result.wal_applied) {
    output << " (wal frames: " << result.frames_applied
           << ", transactions: " << result.transactions_applied << ')';
    return;
  }
  if (result.wal_rolled_back) {
    output << " (wal skipped: quick_check failed after merge)";
    return;
  }
  if (result.wal_skipped) {
    output << " (wal skipped: validation failed)";
    return;
  }
  output << " (wal found: no committed frames applied)";
}

decryption_summary decrypt_targets(const verify_options& options,
  const std::vector<database_target>& targets,
  const std::vector<ksana::key_candidate>& candidates,
  const audit_log& audit,
  std::vector<generated_artifact>& artifacts) {
  std::filesystem::create_directories(options.output_dir);

  decryption_summary summary;
  for (const auto& target : targets) {
    for (const auto& candidate : candidates) {
      if (!ksana::core::validate_key(target.working_path, candidate)) {
        continue;
      }

      const auto output_path = decrypted_output_path(options, target);
      const auto wal_result =
        ksana::core::decrypt_database_with_wal(target.working_path, output_path, candidate);
      std::cout << "decrypted " << target.source_path.filename().string() << " -> "
                << output_path.string();
      print_wal_merge_summary(std::cout, wal_result);
      std::cout << '\n';
      audit.write("database_decrypted",
        "decrypt_database",
        target.source_path.string(),
        "success",
        wal_result.wal_skipped ? "wal skipped" : "",
        output_path.string(),
        std::filesystem::file_size(output_path),
        true);
      record_artifact(artifacts, "decrypted_sqlite", output_path, artifact_sensitivity::critical);
      ++summary.decrypted_count;
      summary.decrypted_sources.insert(target.source_path);
      break;
    }
  }
  return summary;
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

    report_selected_databases(options, targets, audit);

    if (const auto exit_code = handle_pre_execution_gate(options, targets, audit, artifacts)) {
      return *exit_code;
    }

    if (options.snapshot_first) {
      auto snapshot_artifacts = create_snapshots(targets, make_snapshot_copy_options(options));
      artifacts.insert(artifacts.end(), snapshot_artifacts.begin(), snapshot_artifacts.end());
    }

    const auto db_paths = working_paths(targets);
    auto candidates = load_or_scan_candidates(options, db_paths, audit);
    std::cout << "verified candidates: " << candidates.size() << '\n';

    if (candidates.empty()) {
      std::cout.flush();
      std::cerr << "no verified key candidates found\n";
      write_cleanup_report_if_requested(options, artifacts);
      return 1;
    }

    save_key_cache_if_requested(options, db_paths, candidates, audit, artifacts);

    const auto decrypted = decrypt_targets(options, targets, candidates, audit, artifacts);

    std::cout << "decrypted count: " << decrypted.decrypted_count << '\n';
    record_audit_log_artifact_if_requested(options, artifacts);
    write_final_cleanup_report_if_requested(options, artifacts);
    return decrypted.includes_all(targets.size()) ? 0 : 1;
  }
  catch (const std::exception& error) {
    std::cerr << "verify_dbs failed: " << error.what() << '\n';
    print_usage();
    return 1;
  }
}
