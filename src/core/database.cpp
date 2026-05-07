#include "database.h"

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace ksana::core {

namespace {

constexpr std::array<std::byte, 16> sqlite_header {
  std::byte { 'S' },
  std::byte { 'Q' },
  std::byte { 'L' },
  std::byte { 'i' },
  std::byte { 't' },
  std::byte { 'e' },
  std::byte { ' ' },
  std::byte { 'f' },
  std::byte { 'o' },
  std::byte { 'r' },
  std::byte { 'm' },
  std::byte { 'a' },
  std::byte { 't' },
  std::byte { ' ' },
  std::byte { '3' },
  std::byte { 0x00 },
};

std::array<std::byte, 4> little_endian_page_number(std::uint32_t page_number) {
  return {
    static_cast<std::byte>(page_number & 0xff),
    static_cast<std::byte>((page_number >> 8) & 0xff),
    static_cast<std::byte>((page_number >> 16) & 0xff),
    static_cast<std::byte>((page_number >> 24) & 0xff),
  };
}

void aes_256_cbc_decrypt(const std::byte* input, std::size_t input_size, const key_type& enc_key,
  const std::byte* iv, std::byte* output) {
  std::array<std::byte, database_iv_size> iv_copy {};
  std::copy_n(iv, iv_copy.size(), iv_copy.begin());

  EVP_CIPHER_CTX* context = EVP_CIPHER_CTX_new();
  if (context == nullptr) {
    throw std::runtime_error("failed to open aes provider");
  }

  int output_size = 0;
  int final_size = 0;
  const bool ok =
    EVP_DecryptInit_ex(context,
      EVP_aes_256_cbc(),
      nullptr,
      reinterpret_cast<const unsigned char*>(enc_key.data()),
      reinterpret_cast<unsigned char*>(iv_copy.data())) == 1 &&
    EVP_CIPHER_CTX_set_padding(context, 0) == 1 &&
    EVP_DecryptUpdate(context,
      reinterpret_cast<unsigned char*>(output),
      &output_size,
      reinterpret_cast<const unsigned char*>(input),
      static_cast<int>(input_size)) == 1 &&
    EVP_DecryptFinal_ex(
      context, reinterpret_cast<unsigned char*>(output) + output_size, &final_size) == 1;

  EVP_CIPHER_CTX_free(context);

  if (!ok || static_cast<std::size_t>(output_size + final_size) != input_size) {
    throw std::runtime_error("failed to decrypt database page");
  }
}

std::array<std::byte, database_hmac_size> hmac_sha512(const key_type& mac_key,
  const std::byte* data, std::size_t data_size, const std::array<std::byte, 4>& page_number) {
  std::array<std::byte, database_hmac_size> digest {};
  std::vector<std::byte> hmac_data(data_size + page_number.size());
  std::copy_n(data, data_size, hmac_data.begin());
  std::copy(page_number.begin(),
    page_number.end(),
    hmac_data.begin() + static_cast<std::ptrdiff_t>(data_size));

  std::size_t digest_size = 0;
  const auto* result = EVP_Q_mac(nullptr,
    "HMAC",
    nullptr,
    "SHA512",
    nullptr,
    mac_key.data(),
    mac_key.size(),
    reinterpret_cast<const unsigned char*>(hmac_data.data()),
    hmac_data.size(),
    reinterpret_cast<unsigned char*>(digest.data()),
    digest.size(),
    &digest_size);

  if (result == nullptr || digest_size != digest.size()) {
    throw std::runtime_error("failed to calculate page hmac");
  }

  return digest;
}

} // namespace

page_bytes read_page(const std::filesystem::path& path, std::size_t page_number) {
  if (page_number == 0) {
    throw std::invalid_argument("page_number is one-based");
  }

  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open database");
  }

  page_bytes page {};
  input.seekg(static_cast<std::streamoff>((page_number - 1) * database_page_size));
  input.read(reinterpret_cast<char*>(page.data()), static_cast<std::streamsize>(page.size()));

  if (input.gcount() <= 0) {
    throw std::runtime_error("failed to read database page");
  }

  return page;
}

salt_type extract_salt(const page_bytes& page) {
  salt_type salt {};
  std::copy_n(page.begin(), salt.size(), salt.bytes().begin());
  return salt;
}

key_type derive_mac_key(const key_type& enc_key, const salt_type& salt) {
  salt_type mac_salt {};
  std::transform(
    salt.bytes().begin(), salt.bytes().end(), mac_salt.bytes().begin(), [](std::byte value) {
      return static_cast<std::byte>(std::to_integer<unsigned int>(value) ^ 0x3a);
    });

  key_type mac_key {};
  if (PKCS5_PBKDF2_HMAC(reinterpret_cast<const char*>(enc_key.data()),
        static_cast<int>(enc_key.size()),
        reinterpret_cast<const unsigned char*>(mac_salt.data()),
        static_cast<int>(mac_salt.size()),
        2,
        EVP_sha512(),
        static_cast<int>(mac_key.size()),
        reinterpret_cast<unsigned char*>(mac_key.data())) != 1) {
    throw std::runtime_error("failed to derive mac key");
  }

  return mac_key;
}

bool verify_page_hmac(const page_bytes& page, const key_type& enc_key, std::uint32_t page_number) {
  const salt_type salt = extract_salt(page);
  const key_type mac_key = derive_mac_key(enc_key, salt);
  const auto page_number_bytes = little_endian_page_number(page_number);

  const auto digest = hmac_sha512(mac_key,
    page.data() + salt_type::byte_size,
    database_page_size - database_reserve_size + database_iv_size - salt_type::byte_size,
    page_number_bytes);

  return std::memcmp(digest.data(),
           page.data() + database_page_size - database_hmac_size,
           database_hmac_size) == 0;
}

page_bytes decrypt_page(
  const page_bytes& page, const key_type& enc_key, std::uint32_t page_number) {
  page_bytes decrypted {};
  const std::byte* iv = page.data() + database_page_size - database_reserve_size;

  if (page_number == 1) {
    const std::byte* encrypted = page.data() + salt_type::byte_size;
    std::byte* output = decrypted.data() + sqlite_header.size();
    const std::size_t encrypted_size =
      database_page_size - database_reserve_size - salt_type::byte_size;

    std::copy(sqlite_header.begin(), sqlite_header.end(), decrypted.begin());
    aes_256_cbc_decrypt(encrypted, encrypted_size, enc_key, iv, output);
  }
  else {
    const std::byte* encrypted = page.data();
    const std::size_t encrypted_size = database_page_size - database_reserve_size;

    aes_256_cbc_decrypt(encrypted, encrypted_size, enc_key, iv, decrypted.data());
  }

  return decrypted;
}

} // namespace ksana::core
