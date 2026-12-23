#ifndef KSANA_SRC_CORE_DATABASE_H
#define KSANA_SRC_CORE_DATABASE_H

#include <ksana/core/key.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

namespace ksana::core {

constexpr std::size_t database_page_size = 4096;
constexpr std::size_t database_reserve_size = 80;
constexpr std::size_t database_iv_size = 16;
constexpr std::size_t database_hmac_size = 64;

using page_bytes = std::array<std::byte, database_page_size>;

page_bytes read_page(const std::filesystem::path& path, std::size_t page_number);
salt_type extract_salt(const page_bytes& page);
key_type derive_mac_key(const key_type& enc_key, const salt_type& salt);
bool verify_page_hmac(const page_bytes& page, const key_type& enc_key, std::uint32_t page_number);

// Decrypts pages by reusing one cipher context across calls. Each instance
// belongs to a single thread; separate instances can decrypt concurrently for
// the same key.
class page_decryptor {
public:
  explicit page_decryptor(const key_type& enc_key);
  ~page_decryptor();
  page_decryptor(page_decryptor&&) noexcept;
  page_decryptor& operator=(page_decryptor&&) noexcept;
  page_decryptor(const page_decryptor&) = delete;
  page_decryptor& operator=(const page_decryptor&) = delete;

  page_bytes decrypt(const page_bytes& page, std::uint32_t page_number);

private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

} // namespace ksana::core

#endif // KSANA_SRC_CORE_DATABASE_H
