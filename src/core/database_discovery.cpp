#include <ksana/core/database_discovery.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <memory>

namespace ksana::core {

namespace {

constexpr std::array<const char*, 9> known_storage_names {
  "message",
  "contact",
  "favorite",
  "hardlink",
  "session",
  "sns",
  "label",
  "package",
  "search",
};

std::vector<std::filesystem::path> collect_db_files(const std::filesystem::path& directory) {
  std::vector<std::filesystem::path> db_paths;
  if (!std::filesystem::is_directory(directory)) {
    return db_paths;
  }

  for (const auto& entry : std::filesystem::directory_iterator(directory)) {
    if (!entry.is_regular_file()) {
      continue;
    }

    const auto path = entry.path();
    if (path.extension() == ".db") {
      db_paths.push_back(path);
    }
  }

  std::sort(db_paths.begin(), db_paths.end());
  return db_paths;
}

bool looks_like_account_directory(const std::filesystem::path& path) {
  if (!std::filesystem::is_directory(path)) {
    return false;
  }

  const auto filename = path.filename().string();
  return filename.rfind("wxid_", 0) == 0 || std::filesystem::is_directory(path / "db_storage");
}

std::string get_environment_variable(const char* name) {
#ifdef _WIN32
  char* value = nullptr;
  std::size_t value_size = 0;
  if (_dupenv_s(&value, &value_size, name) != 0 || value == nullptr) {
    return {};
  }

  std::unique_ptr<char, decltype(&std::free)> holder(value, std::free);
  return value_size > 0 ? std::string(value) : std::string {};
#else
  const char* value = std::getenv(name);
  return value != nullptr ? std::string(value) : std::string {};
#endif
}

} // namespace

std::filesystem::path default_xwechat_files_root() {
#ifdef _WIN32
  const auto user_profile = get_environment_variable("USERPROFILE");
  if (!user_profile.empty()) {
    const std::array candidates {
      std::filesystem::path(user_profile) / "xwechat_files",
      std::filesystem::path(user_profile) / "Documents" / "xwechat_files",
    };
    for (const auto& candidate : candidates) {
      if (std::filesystem::is_directory(candidate)) {
        return candidate;
      }
    }
    return candidates.front();
  }
#endif

  const auto home = get_environment_variable("HOME");
  if (!home.empty()) {
    return std::filesystem::path(home) / "Documents" / "xwechat_files";
  }

  return {};
}

std::vector<database_group> discover_databases() {
  return discover_databases(default_xwechat_files_root());
}

std::vector<database_group> discover_databases(const std::filesystem::path& xwechat_files_root) {
  std::vector<database_group> groups;
  if (xwechat_files_root.empty() || !std::filesystem::is_directory(xwechat_files_root)) {
    return groups;
  }

  for (const auto& account_entry : std::filesystem::directory_iterator(xwechat_files_root)) {
    const auto account_root = account_entry.path();
    if (!looks_like_account_directory(account_root)) {
      continue;
    }

    const auto db_storage_root = account_root / "db_storage";
    if (!std::filesystem::is_directory(db_storage_root)) {
      continue;
    }

    database_group group {};
    group.account_root = account_root;
    group.db_storage_root = db_storage_root;
    group.account_id = account_root.filename().string();

    for (const auto* storage_name : known_storage_names) {
      auto db_paths = collect_db_files(db_storage_root / storage_name);
      if (!db_paths.empty()) {
        group.databases_by_storage.emplace(storage_name, std::move(db_paths));
      }
    }

    for (const auto& storage_entry : std::filesystem::directory_iterator(db_storage_root)) {
      if (!storage_entry.is_directory()) {
        continue;
      }

      const auto storage_name = storage_entry.path().filename().string();
      if (group.databases_by_storage.find(storage_name) != group.databases_by_storage.end()) {
        continue;
      }

      auto db_paths = collect_db_files(storage_entry.path());
      if (!db_paths.empty()) {
        group.databases_by_storage.emplace(storage_name, std::move(db_paths));
      }
    }

    if (!group.databases_by_storage.empty()) {
      groups.push_back(std::move(group));
    }
  }

  std::sort(
    groups.begin(), groups.end(), [](const database_group& left, const database_group& right) {
      return left.account_id < right.account_id;
    });

  return groups;
}

std::vector<std::filesystem::path> discover_message_databases() {
  return discover_message_databases(default_xwechat_files_root());
}

std::vector<std::filesystem::path> discover_message_databases(
  const std::filesystem::path& xwechat_files_root) {
  std::vector<std::filesystem::path> db_paths;
  for (const auto& group : discover_databases(xwechat_files_root)) {
    const auto message_iter = group.databases_by_storage.find("message");
    if (message_iter == group.databases_by_storage.end()) {
      continue;
    }

    db_paths.insert(db_paths.end(), message_iter->second.begin(), message_iter->second.end());
  }

  std::sort(db_paths.begin(), db_paths.end());
  return db_paths;
}

std::vector<std::filesystem::path> discover_sns_databases() {
  return discover_sns_databases(default_xwechat_files_root());
}

std::vector<std::filesystem::path> discover_sns_databases(
  const std::filesystem::path& xwechat_files_root) {
  std::vector<std::filesystem::path> db_paths;
  for (const auto& group : discover_databases(xwechat_files_root)) {
    const auto sns_iter = group.databases_by_storage.find("sns");
    if (sns_iter == group.databases_by_storage.end()) {
      continue;
    }

    db_paths.insert(db_paths.end(), sns_iter->second.begin(), sns_iter->second.end());
  }

  std::sort(db_paths.begin(), db_paths.end());
  return db_paths;
}

std::vector<std::filesystem::path> flatten_databases(const std::vector<database_group>& groups) {
  std::vector<std::filesystem::path> db_paths;
  for (const auto& group : groups) {
    for (const auto& [_, storage_paths] : group.databases_by_storage) {
      db_paths.insert(db_paths.end(), storage_paths.begin(), storage_paths.end());
    }
  }

  std::sort(db_paths.begin(), db_paths.end());
  return db_paths;
}

} // namespace ksana::core
