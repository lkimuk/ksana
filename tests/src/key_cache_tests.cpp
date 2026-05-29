#include <ksana/core/key_cache.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

std::filesystem::path make_temp_root() {
  const auto root = std::filesystem::temp_directory_path() /
                    ("ksana-key-cache-tests-" + std::to_string(std::rand()));
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root);
  return root;
}

void writes_and_reads_legacy_plaintext_cache() {
  const auto root = make_temp_root();
  const auto cache_path = root / "keys.txt";
  const std::string salt_hex = "00112233445566778899aabbccddeeff";
  const std::string key_hex = "000102030405060708090a0b0c0d0e0f"
                              "101112131415161718191a1b1c1d1e1f";

  {
    std::ofstream output(cache_path);
    output << "# old cache format\n";
    output << salt_hex << ' ' << key_hex << '\n';
  }

  const ksana::core::key_cache_store cache(cache_path);
  const auto entries = cache.load();
  expect(entries.size() == 1, "expected one legacy cache entry");
  expect(entries.front().salt.to_hex() == salt_hex, "legacy cache salt mismatch");
  expect(entries.front().key.to_hex() == key_hex, "legacy cache key mismatch");

  std::filesystem::remove_all(root);
}

void reports_missing_paths() {
  const auto first = std::filesystem::path("first.db");
  const auto second = std::filesystem::path("second.db");
  const auto third = std::filesystem::path("third.db");

  const auto missing =
    ksana::core::database_paths_missing_cached_keys({first, second, third}, {first, third});

  expect(missing.size() == 1, "expected one missing cache path");
  expect(missing.front() == second, "missing cache path mismatch");
}

} // namespace

int main() {
  try {
    writes_and_reads_legacy_plaintext_cache();
    reports_missing_paths();
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
