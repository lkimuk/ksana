#include <ksana/core/key_finder.h>

#include <ksana/core/key_validator.h>

#include "../platform/process_memory.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <exception>
#include <set>
#include <stdexcept>
#include <string>

namespace ksana::core {

namespace {

class database_key_search {
public:
  explicit database_key_search(const std::vector<salt_type>& salts) : wanted_salts_(salt_hexes(salts)) {}

  std::vector<key_candidate> scan_processes() const {
    std::vector<key_candidate> candidates;
    const auto processes =
      platform::find_processes_by_names({ "Weixin.exe", "WeChat.exe", "WeChatAppEx.exe" });

    for (const auto& process : processes) {
      for (const auto& region : platform::list_readable_memory_regions(process.process_id)) {
        const auto data =
          platform::read_process_memory(process.process_id, region.base_address, region.size);
        if (data.empty()) {
          continue;
        }

        auto found = scan_memory_buffer(data, region.base_address, process.process_id);
        candidates.insert(candidates.end(), found.begin(), found.end());
      }
    }

    return candidates;
  }

private:
  static bool is_hex_byte(std::byte value) {
    return std::isxdigit(std::to_integer<unsigned char>(value)) != 0;
  }

  static std::set<std::string> salt_hexes(const std::vector<salt_type>& salts) {
    std::set<std::string> wanted_salts;
    for (const auto& salt : salts) {
      wanted_salts.insert(salt.to_hex());
    }
    return wanted_salts;
  }

  std::vector<key_candidate> scan_memory_buffer(const std::vector<std::byte>& data,
    std::uintptr_t base_address,
    std::uint32_t process_id) const {
    std::vector<key_candidate> candidates;

    for (std::size_t i = 0; i + 99 <= data.size(); ++i) {
      if (data[i] != std::byte { 'x' } || data[i + 1] != std::byte { '\'' }) {
        continue;
      }

      std::size_t j = i + 2;
      while (j < data.size() && is_hex_byte(data[j])) {
        ++j;
      }

      if (j >= data.size() || data[j] != std::byte { '\'' }) {
        continue;
      }

      const std::size_t hex_length = j - (i + 2);
      if (hex_length < 96 || hex_length % 2 != 0) {
        i = j;
        continue;
      }

      const std::string hex(reinterpret_cast<const char*>(data.data() + i + 2), hex_length);
      const std::string key_hex = hex.substr(0, key_type::byte_size * 2);
      const std::string salt_hex = hex.substr(hex.size() - salt_type::byte_size * 2);

      if (!wanted_salts_.empty() && wanted_salts_.find(salt_hex) == wanted_salts_.end()) {
        i = j;
        continue;
      }

      key_candidate candidate {};
      const auto enc_key = key_type::from_hex(key_hex);
      const auto salt = salt_type::from_hex(salt_hex);
      if (enc_key && salt) {
        candidate.enc_key = *enc_key;
        candidate.salt = *salt;
        candidate.process_id = process_id;
        candidate.address = base_address + i;
        candidates.push_back(candidate);
      }

      i = j;
    }

    return candidates;
  }

  std::set<std::string> wanted_salts_;
};

} // namespace

std::vector<key_candidate> find_keys() {
  return database_key_search({}).scan_processes();
}

std::vector<key_candidate> find_keys_for_salts(const std::vector<salt_type>& salts) {
  return database_key_search(salts).scan_processes();
}

std::vector<key_candidate> find_keys_for_databases(
  const std::vector<std::filesystem::path>& db_paths) {
  std::vector<salt_type> salts;
  salts.reserve(db_paths.size());

  for (const auto& db_path : db_paths) {
    try {
      salts.push_back(read_database_salt(db_path));
    } catch (const std::exception&) {
      // Bad or partially copied databases should not abort a batch key search.
    }
  }

  if (salts.empty()) {
    return {};
  }

  auto candidates = find_keys_for_salts(salts);
  std::vector<key_candidate> verified;

  for (const auto& candidate : candidates) {
    for (const auto& db_path : db_paths) {
      try {
        if (!validate_key(db_path, candidate)) {
          continue;
        }
        verified.push_back(candidate);
        break;
      } catch (const std::exception&) {
        // Keep validating the remaining databases in the same batch.
      }
    }
  }

  return verified;
}

} // namespace ksana::core
