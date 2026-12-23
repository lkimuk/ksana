#include <ksana/core/key_cache.h>

#include <ksana/core/key_validator.h>
#include <ksana/core/parallel.h>

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
// clang-format off
#include <windows.h>
#include <wincrypt.h>
#include <dpapi.h>
// clang-format on
#endif

namespace ksana::core {
namespace {

std::string bytes_to_hex(const std::vector<std::uint8_t>& bytes) {
  constexpr char digits[] = "0123456789abcdef";
  std::string result;
  result.reserve(bytes.size() * 2);
  for (const auto byte : bytes) {
    result.push_back(digits[(byte >> 4) & 0x0f]);
    result.push_back(digits[byte & 0x0f]);
  }
  return result;
}

std::optional<std::vector<std::uint8_t>> bytes_from_hex(std::string_view hex) {
  if (hex.size() % 2 != 0) {
    return std::nullopt;
  }

  std::vector<std::uint8_t> bytes;
  bytes.reserve(hex.size() / 2);
  for (std::size_t index = 0; index < hex.size(); index += 2) {
    unsigned int value = 0;
    const auto* first = hex.data() + index;
    const auto* last = first + 2;
    const auto [ptr, ec] = std::from_chars(first, last, value, 16);
    if (ec != std::errc{} || ptr != last || value > 0xff) {
      return std::nullopt;
    }
    bytes.push_back(static_cast<std::uint8_t>(value));
  }
  return bytes;
}

std::string current_epoch_seconds() {
  const auto now = std::chrono::system_clock::now();
  return std::to_string(std::chrono::system_clock::to_time_t(now));
}

std::vector<std::uint8_t> salt_entropy_bytes(const salt_type& salt) {
  std::vector<std::uint8_t> bytes;
  bytes.reserve(salt.size());
  for (const auto byte : salt.bytes()) {
    bytes.push_back(std::to_integer<std::uint8_t>(byte));
  }
  return bytes;
}

bool restrict_file_to_owner(const std::filesystem::path& path) {
  std::error_code error;
  std::filesystem::permissions(path,
    std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
    std::filesystem::perm_options::replace,
    error);
  return !error;
}

#if defined(_WIN32)
class local_blob {
public:
  local_blob() = default;
  local_blob(const local_blob&) = delete;
  local_blob& operator=(const local_blob&) = delete;

  ~local_blob() {
    if (blob_.pbData != nullptr) {
      LocalFree(blob_.pbData);
    }
  }

  [[nodiscard]] DATA_BLOB* out() noexcept { return &blob_; }
  [[nodiscard]] const DATA_BLOB& get() const noexcept { return blob_; }

private:
  DATA_BLOB blob_{};
};

std::optional<std::string> protect_cache_key_with_dpapi(
  const salt_type& salt, std::string_view key_hex) {
  std::vector<std::uint8_t> plaintext(key_hex.begin(), key_hex.end());
  auto entropy_bytes = salt_entropy_bytes(salt);

  DATA_BLOB input{};
  input.cbData = static_cast<DWORD>(plaintext.size());
  input.pbData = plaintext.data();

  DATA_BLOB entropy{};
  entropy.cbData = static_cast<DWORD>(entropy_bytes.size());
  entropy.pbData = entropy_bytes.data();

  local_blob output;
  if (!CryptProtectData(&input,
        L"ksana key cache",
        &entropy,
        nullptr,
        nullptr,
        CRYPTPROTECT_UI_FORBIDDEN,
        output.out())) {
    return std::nullopt;
  }

  const auto& output_blob = output.get();
  std::vector<std::uint8_t> protected_bytes(
    output_blob.pbData, output_blob.pbData + output_blob.cbData);
  return bytes_to_hex(protected_bytes);
}

std::optional<key_type> unprotect_cache_key_with_dpapi(
  const salt_type& salt, std::string_view protected_hex) {
  const auto protected_bytes = bytes_from_hex(protected_hex);
  if (!protected_bytes) {
    return std::nullopt;
  }
  auto input_bytes = *protected_bytes;
  auto entropy_bytes = salt_entropy_bytes(salt);

  DATA_BLOB input{};
  input.cbData = static_cast<DWORD>(input_bytes.size());
  input.pbData = input_bytes.data();

  DATA_BLOB entropy{};
  entropy.cbData = static_cast<DWORD>(entropy_bytes.size());
  entropy.pbData = entropy_bytes.data();

  local_blob output;
  if (!CryptUnprotectData(
        &input, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, output.out())) {
    return std::nullopt;
  }

  const auto& output_blob = output.get();
  std::string key_hex(reinterpret_cast<const char*>(output_blob.pbData),
    reinterpret_cast<const char*>(output_blob.pbData) + output_blob.cbData);
  return key_type::from_hex(key_hex);
}
#endif

std::optional<std::string> encode_key_cache_line(
  std::string_view salt_hex, std::string_view key_hex) {
  const auto salt = salt_type::from_hex(salt_hex);
  const auto key = key_type::from_hex(key_hex);
  if (!salt || !key) {
    return std::nullopt;
  }

#if defined(_WIN32)
  const auto protected_hex = protect_cache_key_with_dpapi(*salt, key->to_hex());
  if (!protected_hex) {
    return std::nullopt;
  }
  return "dpapi " + salt->to_hex() + ' ' + *protected_hex;
#else
  return salt->to_hex() + ' ' + key->to_hex();
#endif
}

} // namespace

key_cache_store::key_cache_store(std::filesystem::path path) : path_(std::move(path)) {}

const std::filesystem::path& key_cache_store::path() const noexcept { return path_; }

std::vector<key_cache_entry> key_cache_store::load() const {
  std::ifstream input(path_);
  if (!input) {
    return {};
  }

  std::vector<key_cache_entry> entries;
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream parts(line);
    std::string format_or_salt;
    std::string salt_hex;
    std::string key_hex;
    parts >> format_or_salt >> salt_hex >> key_hex;

    if (format_or_salt == "dpapi") {
#if defined(_WIN32)
      const auto salt = salt_type::from_hex(salt_hex);
      if (!salt) {
        continue;
      }
      const auto key = unprotect_cache_key_with_dpapi(*salt, key_hex);
      if (!key) {
        continue;
      }
      entries.push_back({.salt = *salt, .key = *key});
#endif
      continue;
    }

    key_hex = salt_hex;
    salt_hex = format_or_salt;
    const auto salt = salt_type::from_hex(salt_hex);
    const auto key = key_type::from_hex(key_hex);
    if (!salt || !key) {
      continue;
    }
    entries.push_back({.salt = *salt, .key = *key});
  }
  return entries;
}

void key_cache_store::save(const std::vector<std::filesystem::path>& db_paths,
  const std::vector<key_candidate>& candidates) const {
  std::map<std::string, std::string> cache_entries;

  const auto existing_entries = load();
  for (const auto& entry : existing_entries) {
    cache_entries[entry.salt.to_hex()] = entry.key.to_hex();
  }

  for (const auto& db_path : db_paths) {
    salt_type salt;
    try {
      salt = read_database_salt(db_path);
    }
    catch (const std::exception&) {
      continue;
    }

    for (const auto& candidate : candidates) {
      try {
        if (validate_key(db_path, candidate)) {
          cache_entries[salt.to_hex()] = candidate.enc_key.to_hex();
          break;
        }
      }
      catch (const std::exception&) {
      }
    }
  }

  if (!path_.parent_path().empty()) {
    std::filesystem::create_directories(path_.parent_path());
  }
  std::ofstream output(path_, std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to write key cache: " + path_.string());
  }
  output << "# ksana key cache v1\n";
  output << "# sensitive: stores database raw keys by salt; keep on trusted local storage only\n";
#if defined(_WIN32)
  output << "# protection: windows-dpapi-current-user\n";
  output << "# format: dpapi <salt_hex> <protected_blob_hex>\n";
#else
  output << "# protection: plaintext\n";
  output << "# format: <salt_hex> <key_hex>\n";
#endif
  output << "# saved_at_epoch: " << current_epoch_seconds() << '\n';
  output << "# source_db_count: " << db_paths.size() << '\n';
  for (const auto& [salt_hex, key_hex] : cache_entries) {
    const auto line = encode_key_cache_line(salt_hex, key_hex);
    if (!line) {
      throw std::runtime_error("failed to protect key cache entry");
    }
    output << *line << '\n';
  }
  output.close();
  if (!restrict_file_to_owner(path_)) {
    std::cerr << "warning: failed to restrict key cache permissions: " << path_.string() << '\n';
  }
}

key_cache_validation_result validate_cached_keys(
  const std::vector<std::filesystem::path>& db_paths, const std::vector<key_cache_entry>& entries) {
  key_cache_validation_result result;
  if (db_paths.empty() || entries.empty()) {
    return result;
  }

  // Each database is read-only work with its own output slot, so results can
  // be computed concurrently and merged in database order.
  constexpr std::size_t parallel_threshold = 8;
  std::vector<std::optional<key_candidate>> per_db(db_paths.size());
  const auto workers =
    resolve_parallel_workers(0, db_paths.size(), parallel_threshold);
  parallel_for(db_paths.size(), workers, [&](std::size_t index) {
    const auto& db_path = db_paths[index];
    salt_type db_salt;
    try {
      db_salt = read_database_salt(db_path);
    }
    catch (const std::exception&) {
      return;
    }

    for (const auto& entry : entries) {
      if (entry.salt != db_salt) {
        continue;
      }
      try {
        if (!validate_key(db_path, entry.key)) {
          continue;
        }

        key_candidate candidate;
        candidate.enc_key = entry.key;
        candidate.salt = entry.salt;
        per_db[index] = candidate;
        return;
      }
      catch (const std::exception&) {
      }
    }
  });

  for (std::size_t index = 0; index < db_paths.size(); ++index) {
    if (!per_db[index]) {
      continue;
    }
    result.candidates.push_back(*per_db[index]);
    result.covered_paths.insert(db_paths[index]);
  }

  return result;
}

std::vector<std::filesystem::path> database_paths_missing_cached_keys(
  const std::vector<std::filesystem::path>& db_paths,
  const std::set<std::filesystem::path>& covered_paths) {
  std::vector<std::filesystem::path> missing;
  for (const auto& db_path : db_paths) {
    if (covered_paths.find(db_path) == covered_paths.end()) {
      missing.push_back(db_path);
    }
  }
  return missing;
}

} // namespace ksana::core
