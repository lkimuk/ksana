#include <ksana/core/decryptor.h>
#include <ksana/core/key_validator.h>

#include "database.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace ksana::core {

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path, const key_type& enc_key) {
  if (!validate_key(encrypted_db_path, enc_key)) {
    throw std::runtime_error("database key validation failed");
  }

  const auto file_size = std::filesystem::file_size(encrypted_db_path);
  const auto page_count =
    static_cast<std::size_t>((file_size + database_page_size - 1) / database_page_size);

  if (output_db_path.has_parent_path()) {
    std::filesystem::create_directories(output_db_path.parent_path());
  }

  std::ofstream output(output_db_path, std::ios::binary | std::ios::trunc);
  if (!output) {
    throw std::runtime_error("failed to open output database");
  }

  for (std::size_t index = 0; index < page_count; ++index) {
    const auto page_number = static_cast<std::uint32_t>(index + 1);
    const page_bytes encrypted_page = read_page(encrypted_db_path, page_number);
    const page_bytes decrypted_page = decrypt_page(encrypted_page, enc_key, page_number);
    output.write(reinterpret_cast<const char*>(decrypted_page.data()),
      static_cast<std::streamsize>(decrypted_page.size()));
  }
}

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path, const key_candidate& candidate) {
  decrypt_database(encrypted_db_path, output_db_path, candidate.enc_key);
}

} // namespace ksana::core
