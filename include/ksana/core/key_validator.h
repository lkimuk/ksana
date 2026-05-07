#ifndef KSANA_CORE_KEY_VALIDATOR_H
#define KSANA_CORE_KEY_VALIDATOR_H

#include <ksana/core/key.hpp>

#include <filesystem>

namespace ksana::core {

salt_type read_database_salt(const std::filesystem::path& db_path);
bool validate_key(const std::filesystem::path& db_path, const key_type& enc_key);
bool validate_key(const std::filesystem::path& db_path, const key_candidate& candidate);

} // namespace ksana::core

#endif // KSANA_CORE_KEY_VALIDATOR_H
