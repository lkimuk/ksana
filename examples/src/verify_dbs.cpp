#include <ksana/ksana.h>

#include "example_support.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <set>
#include <string_view>
#include <vector>

namespace {

std::vector<std::filesystem::path> collect_db_paths(int argc, char** argv) {
  std::vector<std::filesystem::path> db_paths;

  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--all") {
      continue;
    }

    const std::filesystem::path path(argv[i]);
    if (std::filesystem::is_directory(path)) {
      for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".db") {
          db_paths.push_back(entry.path());
        }
      }
      continue;
    }

    if (std::filesystem::is_regular_file(path)) {
      db_paths.push_back(path);
    }
  }

  return db_paths;
}

bool sqlite_quick_check_ok(const std::filesystem::path& db_path) {
  try {
    const ksana::examples::sqlite_database sqlite(db_path);
    const auto rows = sqlite.rows("pragma quick_check;");
    return rows.size() == 1 && rows.front().size() == 1 && rows.front().front() == "ok";
  }
  catch (const std::exception&) {
    return false;
  }
}

} // namespace

int main(int argc, char** argv) {
  const auto all_mode = argc >= 2 && std::string_view(argv[1]) == "--all";
  const auto db_paths = all_mode ? ksana::core::flatten_databases(ksana::core::discover_databases())
                        : argc < 2 ? ksana::core::discover_message_databases()
                                   : collect_db_paths(argc, argv);
  if (db_paths.empty()) {
    std::cerr << "no db files found\n";
    std::cerr << "usage: verify_dbs [--all] [db-file-or-directory] [...]\n";
    return 1;
  }

  std::cout << "db files: " << db_paths.size() << '\n';
  for (const auto& db_path : db_paths) {
    std::cout << "  " << db_path.string() << '\n';
  }

  const auto candidates = ksana::core::find_keys_for_databases(db_paths);
  std::cout << "verified candidates: " << candidates.size() << '\n';

  if (candidates.empty()) {
    return 1;
  }

  const auto output_dir = std::filesystem::current_path() / "build" / "verify_output";
  std::filesystem::create_directories(output_dir);
  std::size_t decrypted_count = 0;
  std::set<std::filesystem::path> decrypted_paths;

  for (const auto& db_path : db_paths) {
    for (const auto& candidate : candidates) {
      if (!ksana::core::validate_key(db_path, candidate)) {
        continue;
      }

      const auto output_path = output_dir / (db_path.filename().string() + ".sqlite");
      const auto wal_result =
        ksana::core::decrypt_database_with_wal(db_path, output_path, candidate);
      std::cout << "decrypted " << db_path.filename().string() << " -> " << output_path.string();
      if (wal_result.wal_found) {
        if (sqlite_quick_check_ok(output_path)) {
          std::cout << " (wal frames: " << wal_result.frames_applied
                    << ", transactions: " << wal_result.transactions_applied << ')';
        }
        else {
          ksana::core::decrypt_database(db_path, output_path, candidate);
          std::cout << " (wal skipped: quick_check failed after merge)";
        }
      }
      std::cout << '\n';
      ++decrypted_count;
      decrypted_paths.insert(db_path);
      break;
    }
  }

  std::cout << "decrypted count: " << decrypted_count << '\n';
  return decrypted_paths.size() == db_paths.size() ? 0 : 1;
}
