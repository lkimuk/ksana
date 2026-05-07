#ifndef KSANA_CORE_DECRYPTOR_H
#define KSANA_CORE_DECRYPTOR_H

#include <ksana/core/key.hpp>

#include <filesystem>

namespace ksana::core {

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path, const key_type& enc_key);

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path, const key_candidate& candidate);

} // namespace ksana::core

#endif // KSANA_CORE_DECRYPTOR_H
