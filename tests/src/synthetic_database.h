#pragma once

#include <ksana/core/key.hpp>
#include <openssl/evp.h>
#include <openssl/hmac.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace ksana::test {

constexpr std::size_t page_size = 4096;
constexpr std::size_t reserve_size = 80;
constexpr std::size_t iv_size = 16;
constexpr std::size_t hmac_size = 64;
constexpr std::size_t payload_size = page_size - reserve_size;
constexpr std::size_t salt_size = 16;

inline void expect(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

inline ksana::key_type test_key(std::uint8_t seed) {
  ksana::key_type key;
  for (std::size_t index = 0; index < key.size(); ++index) {
    key.data()[index] = static_cast<std::byte>((seed + index * 7) & 0xff);
  }
  return key;
}

inline ksana::salt_type test_salt(std::uint8_t seed) {
  ksana::salt_type salt;
  for (std::size_t index = 0; index < salt.size(); ++index) {
    salt.data()[index] = static_cast<std::byte>((seed * 13 + index) & 0xff);
  }
  return salt;
}

inline void derive_mac_key(const ksana::key_type& key,
  const ksana::salt_type& salt,
  std::array<unsigned char, 32>& mac_key) {
  std::array<unsigned char, salt_size> mac_salt {};
  for (std::size_t index = 0; index < salt_size; ++index) {
    const auto value = std::to_integer<unsigned int>(salt.data()[index]);
    mac_salt[index] = static_cast<unsigned char>(value ^ 0x3a);
  }
  const auto ok = PKCS5_PBKDF2_HMAC(reinterpret_cast<const char*>(key.data()),
    static_cast<int>(key.size()),
    mac_salt.data(),
    static_cast<int>(mac_salt.size()),
    2,
    EVP_sha512(),
    static_cast<int>(mac_key.size()),
    mac_key.data());
  expect(ok == 1, "failed to derive test mac key");
}

inline std::vector<std::byte> fill_pattern(std::size_t size, std::uint32_t page_number, std::uint8_t seed) {
  std::vector<std::byte> bytes(size);
  for (std::size_t index = 0; index < size; ++index) {
    bytes[index] = static_cast<std::byte>((page_number * 31 + index * 5 + seed) & 0xff);
  }
  return bytes;
}

// Mirrors the on-disk layout read by database.cpp: salt in page 1, AES-256-CBC
// payload, IV in the reserved tail and HMAC-SHA512 over payload+IV+page number.
inline void write_synthetic_encrypted_database(const std::filesystem::path& path,
  std::size_t pages,
  const ksana::key_type& key,
  const ksana::salt_type& salt) {
  std::array<unsigned char, 32> mac_key {};
  derive_mac_key(key, salt, mac_key);

  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to create synthetic encrypted database");
  }

  for (std::size_t index = 0; index < pages; ++index) {
    const auto page_number = static_cast<std::uint32_t>(index + 1);
    const bool first = page_number == 1;
    const auto cipher_size = first ? payload_size - salt_size : payload_size;
    const auto plaintext = fill_pattern(payload_size, page_number, 9);

    std::array<std::byte, page_size> page {};
    if (first) {
      for (std::size_t i = 0; i < salt_size; ++i) {
        page[i] = salt.data()[i];
      }
    }
    const auto payload_offset = first ? salt_size : std::size_t { 0 };
    std::array<unsigned char, iv_size> iv {};
    for (std::size_t i = 0; i < iv_size; ++i) {
      iv[i] = static_cast<unsigned char>((page_number * 17 + i * 3) & 0xff);
    }

    std::vector<unsigned char> cipher(cipher_size + 16);
    int first_size = 0;
    int final_size = 0;
    auto* context = EVP_CIPHER_CTX_new();
    expect(context != nullptr, "failed to allocate test cipher context");
    const auto ok =
      EVP_EncryptInit_ex(context, EVP_aes_256_cbc(), nullptr,
        reinterpret_cast<const unsigned char*>(key.data()), iv.data()) == 1 &&
      EVP_CIPHER_CTX_set_padding(context, 0) == 1 &&
      EVP_EncryptUpdate(context, cipher.data(), &first_size,
        reinterpret_cast<const unsigned char*>(plaintext.data() + payload_offset),
        static_cast<int>(cipher_size)) == 1 &&
      EVP_EncryptFinal_ex(context, cipher.data() + first_size, &final_size) == 1;
    EVP_CIPHER_CTX_free(context);
    expect(ok && static_cast<std::size_t>(first_size + final_size) == cipher_size,
      "failed to encrypt synthetic page");

    for (std::size_t i = 0; i < cipher_size; ++i) {
      page[payload_offset + i] = static_cast<std::byte>(cipher[i]);
    }
    for (std::size_t i = 0; i < iv_size; ++i) {
      page[payload_size + i] = static_cast<std::byte>(iv[i]);
    }

    // verify_page_hmac authenticates bytes [16, page_size - 64) plus the
    // little-endian page number.
    std::vector<unsigned char> hmac_data(page_size - salt_size - hmac_size + 4);
    std::size_t cursor = 0;
    for (std::size_t i = salt_size; i < page_size - hmac_size; ++i) {
      hmac_data[cursor++] = static_cast<unsigned char>(std::to_integer<unsigned int>(page[i]));
    }
    for (std::size_t i = 0; i < 4; ++i) {
      hmac_data[cursor++] = static_cast<unsigned char>((page_number >> (i * 8)) & 0xff);
    }

    std::array<unsigned char, 64> digest {};
    unsigned int digest_size = 0;
    expect(HMAC(EVP_sha512(), mac_key.data(), static_cast<int>(mac_key.size()),
             hmac_data.data(), hmac_data.size(), digest.data(), &digest_size) != nullptr &&
             digest_size == digest.size(),
      "failed to compute synthetic page hmac");
    for (std::size_t i = 0; i < hmac_size; ++i) {
      page[page_size - hmac_size + i] = static_cast<std::byte>(digest[i]);
    }
    output.write(reinterpret_cast<const char*>(page.data()),
      static_cast<std::streamsize>(page.size()));
    if (!output) {
      throw std::runtime_error("failed to write synthetic encrypted page");
    }
  }
  output.close();
  expect(output.good(), "failed to close synthetic test file");
}

} // namespace ksana::test
