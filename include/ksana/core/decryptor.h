#ifndef KSANA_CORE_DECRYPTOR_H
#define KSANA_CORE_DECRYPTOR_H

#include <ksana/core/key.hpp>

#include <cstddef>
#include <filesystem>

namespace ksana::core {

struct database_wal_merge_result {
  bool wal_found = false;
  bool wal_applied = false;
  bool wal_skipped = false;
  bool wal_rolled_back = false;
  std::size_t frames_applied = 0;
  std::size_t transactions_applied = 0;
};

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key);

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key);

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate);

} // namespace ksana::core

#endif // KSANA_CORE_DECRYPTOR_H
