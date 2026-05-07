#include <ksana/core/key_validator.h>

#include "database.h"

namespace ksana::core {

salt_type read_database_salt(const std::filesystem::path& db_path) {
  return extract_salt(read_page(db_path, 1));
}

bool validate_key(const std::filesystem::path& db_path, const key_type& enc_key) {
  return verify_page_hmac(read_page(db_path, 1), enc_key, 1);
}

bool validate_key(const std::filesystem::path& db_path, const key_candidate& candidate) {
  return validate_key(db_path, candidate.enc_key);
}

} // namespace ksana::core
