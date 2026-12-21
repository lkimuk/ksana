#include <ksana/core/key_finder.h>

#include <ksana/core/key_validator.h>

#include "../platform/process_memory.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <exception>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ksana::core {

namespace {

// Weixin 4.1.10+ keeps WCDB cipher config blobs in memory as x'<key><salt>'
// literals XOR-obfuscated with this fixed 32-byte mask. The same constant is
// stored in Weixin.dll .rdata (verified on 4.2.0.53, file offset 0x92f4630).
constexpr std::array<std::byte, key_type::byte_size> config_cipher_mask {
  std::byte { 0xd2 }, std::byte { 0xc7 }, std::byte { 0x44 }, std::byte { 0x24 },
  std::byte { 0x58 }, std::byte { 0x02 }, std::byte { 0x00 }, std::byte { 0x00 },
  std::byte { 0x00 }, std::byte { 0x48 }, std::byte { 0x89 }, std::byte { 0x44 },
  std::byte { 0x24 }, std::byte { 0x50 }, std::byte { 0x48 }, std::byte { 0x8b },
  std::byte { 0x45 }, std::byte { 0x00 }, std::byte { 0x48 }, std::byte { 0x84 },
  std::byte { 0x4c }, std::byte { 0x24 }, std::byte { 0x48 }, std::byte { 0x48 },
  std::byte { 0x89 }, std::byte { 0x44 }, std::byte { 0x25 }, std::byte { 0x40 },
  std::byte { 0x48 }, std::byte { 0x58 }, std::byte { 0x4c }, std::byte { 0x24 },
};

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

  static std::byte mask_byte(std::byte value, std::size_t offset) {
    return value ^ config_cipher_mask[offset % config_cipher_mask.size()];
  }

  std::vector<key_candidate> scan_memory_buffer(const std::vector<std::byte>& data,
    std::uintptr_t base_address,
    std::uint32_t process_id) const {
    std::vector<key_candidate> candidates;

    for (std::size_t i = 0; i + 99 <= data.size(); ++i) {
      bool masked = false;
      if (data[i] == std::byte { 'x' } && data[i + 1] == std::byte { '\'' }) {
        masked = false;
      } else if (mask_byte(data[i], 0) == std::byte { 'x' } &&
                 mask_byte(data[i + 1], 1) == std::byte { '\'' }) {
        masked = true;
      } else {
        continue;
      }

      const auto decoded = [&](std::size_t index) {
        return masked ? mask_byte(data[index], index - i) : data[index];
      };

      std::size_t j = i + 2;
      while (j < data.size() && is_hex_byte(decoded(j))) {
        ++j;
      }

      if (j >= data.size() || decoded(j) != std::byte { '\'' }) {
        continue;
      }

      const std::size_t hex_length = j - (i + 2);
      if (hex_length < 96 || hex_length % 2 != 0 || j - i > 400) {
        i = j;
        continue;
      }

      std::string hex;
      hex.reserve(hex_length);
      for (std::size_t k = i + 2; k < j; ++k) {
        hex.push_back(static_cast<char>(std::to_integer<unsigned char>(decoded(k))));
      }
      const std::string key_hex = hex.substr(0, key_type::byte_size * 2);
      const std::string salt_hex = hex.substr(hex.size() - salt_type::byte_size * 2);

      key_candidate candidate {};
      const auto enc_key = key_type::from_hex(key_hex);
      const auto salt = salt_type::from_hex(salt_hex);
      if (enc_key && salt) {
        if (wanted_salts_.empty() || wanted_salts_.find(salt->to_hex()) != wanted_salts_.end()) {
          candidate.enc_key = *enc_key;
          candidate.salt = *salt;
          candidate.process_id = process_id;
          candidate.address = base_address + i;
          candidates.push_back(candidate);
        }
      }

      i = j;
    }

    return candidates;
  }

  std::set<std::string> wanted_salts_;
};

// Legacy codec-context mask extracted from Weixin.dll 4.1.10.53. Kept as a
// fallback for clients that do not expose the Config.Cipher blobs.
constexpr std::array<std::byte, key_type::byte_size> codec_key_mask {
  std::byte { 0x55 },
  std::byte { 0xe8 },
  std::byte { 0x9c },
  std::byte { 0x9f },
  std::byte { 0xcc },
  std::byte { 0x23 },
  std::byte { 0xe3 },
  std::byte { 0x28 },
  std::byte { 0x3f },
  std::byte { 0x46 },
  std::byte { 0x54 },
  std::byte { 0xd4 },
  std::byte { 0xf9 },
  std::byte { 0xd7 },
  std::byte { 0x23 },
  std::byte { 0x7e },
  std::byte { 0x4a },
  std::byte { 0xcc },
  std::byte { 0x82 },
  std::byte { 0xe5 },
  std::byte { 0xca },
  std::byte { 0xd1 },
  std::byte { 0x41 },
  std::byte { 0x2c },
  std::byte { 0x5f },
  std::byte { 0xc6 },
  std::byte { 0x59 },
  std::byte { 0xcb },
  std::byte { 0x2a },
  std::byte { 0x33 },
  std::byte { 0xad },
  std::byte { 0xaf },
};

std::uint32_t read_u32_le(const std::vector<std::byte>& data, std::size_t offset) {
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < sizeof(value); ++i) {
    value |= static_cast<std::uint32_t>(std::to_integer<unsigned char>(data[offset + i]))
             << (i * 8);
  }
  return value;
}

std::uint64_t read_u64_le(const std::vector<std::byte>& data, std::size_t offset) {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < sizeof(value); ++i) {
    value |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(data[offset + i]))
             << (i * 8);
  }
  return value;
}

bool plausible_user_pointer(std::uint64_t value) {
  return value >= 0x10000ull && value < 0x0000800000000000ull;
}

key_type read_raw_key(const std::vector<std::byte>& data) {
  key_type key;
  std::copy_n(data.begin(), key.size(), key.bytes().begin());
  return key;
}

key_type decode_masked_codec_key(const std::vector<std::byte>& data) {
  key_type key;
  for (std::size_t i = 0; i < key.size(); ++i) {
    key.bytes()[i] = data[i] ^ codec_key_mask[i];
  }
  return key;
}

class codec_context_key_search {
public:
  explicit codec_context_key_search(std::vector<std::filesystem::path> db_paths)
    : db_paths_(std::move(db_paths)) {}

  std::vector<key_candidate> scan_processes() const {
    std::vector<key_candidate> verified;
    std::set<std::string> seen;
    const auto processes =
      platform::find_processes_by_names({ "Weixin.exe", "WeChat.exe", "WeChatAppEx.exe" });

    for (const auto& process : processes) {
      for (const auto& region : platform::list_readable_memory_regions(process.process_id)) {
        const auto data =
          platform::read_process_memory(process.process_id, region.base_address, region.size);
        if (data.size() < minimum_context_size) {
          continue;
        }
        scan_region(process.process_id, region.base_address, data, verified, seen);
      }
    }
    return verified;
  }

private:
  static constexpr std::size_t minimum_context_size = 128;

  void scan_region(std::uint32_t process_id,
    std::uintptr_t base_address,
    const std::vector<std::byte>& data,
    std::vector<key_candidate>& verified,
    std::set<std::string>& seen) const {
    for (std::size_t offset = 0; offset + minimum_context_size <= data.size(); offset += 8) {
      if (read_u32_le(data, offset + 16) != key_type::byte_size) {
        continue;
      }

      const auto context_address = base_address + offset;
      scan_context_holder(process_id,
        context_address,
        read_u64_le(data, offset + 104),
        verified,
        seen);
      scan_context_holder(process_id,
        context_address,
        read_u64_le(data, offset + 112),
        verified,
        seen);
    }
  }

  void scan_context_holder(std::uint32_t process_id,
    std::uintptr_t context_address,
    std::uint64_t holder_address,
    std::vector<key_candidate>& verified,
    std::set<std::string>& seen) const {
    if (!plausible_user_pointer(holder_address)) {
      return;
    }

    const auto holder = platform::read_process_memory(process_id,
      static_cast<std::uintptr_t>(holder_address),
      32);
    if (holder.size() < 24) {
      return;
    }

    scan_key_pointer(process_id,
      context_address,
      static_cast<std::uintptr_t>(read_u64_le(holder, 8)),
      verified,
      seen);
    scan_key_pointer(process_id,
      context_address,
      static_cast<std::uintptr_t>(read_u64_le(holder, 16)),
      verified,
      seen);
  }

  void scan_key_pointer(std::uint32_t process_id,
    std::uintptr_t context_address,
    std::uintptr_t key_address,
    std::vector<key_candidate>& verified,
    std::set<std::string>& seen) const {
    if (!plausible_user_pointer(key_address)) {
      return;
    }

    const auto key_bytes =
      platform::read_process_memory(process_id, key_address, key_type::byte_size);
    if (key_bytes.size() != key_type::byte_size) {
      return;
    }

    add_if_verified(read_raw_key(key_bytes), process_id, key_address, verified, seen);
    add_if_verified(decode_masked_codec_key(key_bytes), process_id, key_address, verified, seen);
  }

  void add_if_verified(const key_type& key,
    std::uint32_t process_id,
    std::uintptr_t address,
    std::vector<key_candidate>& verified,
    std::set<std::string>& seen) const {
    for (const auto& db_path : db_paths_) {
      try {
        if (!validate_key(db_path, key)) {
          continue;
        }

        const auto salt = read_database_salt(db_path);
        const auto identity = key.to_hex() + ":" + salt.to_hex();
        if (!seen.insert(identity).second) {
          continue;
        }

        verified.push_back(key_candidate {
          key,
          salt,
          process_id,
          address,
        });
      } catch (const std::exception&) {
        // Keep scanning other targets and candidate buffers.
      }
    }
  }

  std::vector<std::filesystem::path> db_paths_;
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
  auto codec_candidates = codec_context_key_search(db_paths).scan_processes();
  candidates.insert(candidates.end(), codec_candidates.begin(), codec_candidates.end());

  std::vector<key_candidate> verified;
  std::set<std::string> seen_verified;

  for (const auto& candidate : candidates) {
    for (const auto& db_path : db_paths) {
      try {
        if (!validate_key(db_path, candidate)) {
          continue;
        }
        const auto salt = read_database_salt(db_path);
        const auto identity = candidate.enc_key.to_hex() + ":" + salt.to_hex();
        if (!seen_verified.insert(identity).second) {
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
