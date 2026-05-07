#ifndef KSANA_CORE_KEY_FINDER_H
#define KSANA_CORE_KEY_FINDER_H

#include <ksana/core/key.hpp>

#include <filesystem>
#include <vector>

namespace ksana::core {

std::vector<key_candidate> find_keys();
std::vector<key_candidate> find_keys_for_salts(const std::vector<salt_type>& salts);
std::vector<key_candidate> find_keys_for_databases(
  const std::vector<std::filesystem::path>& db_paths);

} // namespace ksana::core

#endif // KSANA_CORE_KEY_FINDER_H
