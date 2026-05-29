#ifndef KSANA_CORE_KEY_CACHE_H
#define KSANA_CORE_KEY_CACHE_H

#include <ksana/core/key.hpp>

#include <filesystem>
#include <set>
#include <vector>

namespace ksana::core {

struct key_cache_entry {
  salt_type salt;
  key_type key;
};

struct key_cache_validation_result {
  std::vector<key_candidate> candidates;
  std::set<std::filesystem::path> covered_paths;
};

class key_cache_store {
public:
  explicit key_cache_store(std::filesystem::path path);

  [[nodiscard]] const std::filesystem::path& path() const noexcept;

  [[nodiscard]] std::vector<key_cache_entry> load() const;

  void save(const std::vector<std::filesystem::path>& db_paths,
    const std::vector<key_candidate>& candidates) const;

private:
  std::filesystem::path path_;
};

key_cache_validation_result validate_cached_keys(
  const std::vector<std::filesystem::path>& db_paths, const std::vector<key_cache_entry>& entries);

std::vector<std::filesystem::path> database_paths_missing_cached_keys(
  const std::vector<std::filesystem::path>& db_paths,
  const std::set<std::filesystem::path>& covered_paths);

} // namespace ksana::core

#endif // KSANA_CORE_KEY_CACHE_H
