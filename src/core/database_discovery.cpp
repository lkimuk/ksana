#include <ksana/core/database_discovery.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <memory>
#include <string_view>
#include <utility>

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

class environment {
public:
  static std::string get(const char* name) {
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
};

class database_file_collector {
public:
  static std::vector<std::filesystem::path> collect(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> db_paths;
    if (!std::filesystem::is_directory(directory)) {
      return db_paths;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
      if (entry.is_regular_file() && entry.path().extension() == ".db") {
        db_paths.push_back(entry.path());
      }
    }

    std::sort(db_paths.begin(), db_paths.end());
    return db_paths;
  }
};

class account_directory {
public:
  explicit account_directory(std::filesystem::path path) : path_(std::move(path)) {}

  bool looks_valid() const {
    if (!std::filesystem::is_directory(path_)) {
      return false;
    }

    const auto filename = path_.filename().string();
    return filename.rfind("wxid_", 0) == 0 || std::filesystem::is_directory(path_ / "db_storage");
  }

  const std::filesystem::path& path() const noexcept { return path_; }

private:
  std::filesystem::path path_;
};

class database_group_builder {
public:
  explicit database_group_builder(std::filesystem::path account_root)
    : group_ {
        account_root,
        account_root / "db_storage",
        account_root.filename().string(),
        {},
      } {}

  bool can_build() const { return std::filesystem::is_directory(group_.db_storage_root); }

  database_group build() {
    collect_known_storages();
    collect_remaining_storages();
    return std::move(group_);
  }

private:
  void add_storage(const std::filesystem::path& storage_root) {
    const auto storage_name = storage_root.filename().string();
    if (group_.databases_by_storage.find(storage_name) != group_.databases_by_storage.end()) {
      return;
    }

    auto db_paths = database_file_collector::collect(storage_root);
    if (!db_paths.empty()) {
      group_.databases_by_storage.emplace(storage_name, std::move(db_paths));
    }
  }

  void collect_known_storages() {
    for (const auto* storage_name : known_storage_names) {
      add_storage(group_.db_storage_root / storage_name);
    }
  }

  void collect_remaining_storages() {
    for (const auto& storage_entry : std::filesystem::directory_iterator(group_.db_storage_root)) {
      if (storage_entry.is_directory()) {
        add_storage(storage_entry.path());
      }
    }
  }

  database_group group_;
};

class database_group_collection {
public:
  explicit database_group_collection(std::vector<database_group> groups)
    : groups_(std::move(groups)) {}

  std::vector<std::filesystem::path> flatten_storage(std::string_view storage_name) const {
    std::vector<std::filesystem::path> db_paths;
    for (const auto& group : groups_) {
      const auto iter = group.databases_by_storage.find(std::string(storage_name));
      if (iter != group.databases_by_storage.end()) {
        db_paths.insert(db_paths.end(), iter->second.begin(), iter->second.end());
      }
    }

    std::sort(db_paths.begin(), db_paths.end());
    return db_paths;
  }

  std::vector<std::filesystem::path> flatten_all() const {
    std::vector<std::filesystem::path> db_paths;
    for (const auto& group : groups_) {
      for (const auto& [_, storage_paths] : group.databases_by_storage) {
        db_paths.insert(db_paths.end(), storage_paths.begin(), storage_paths.end());
      }
    }

    std::sort(db_paths.begin(), db_paths.end());
    return db_paths;
  }

private:
  std::vector<database_group> groups_;
};

class xwechat_root_locator {
public:
  static std::filesystem::path locate() {
#ifdef _WIN32
    const auto user_profile = environment::get("USERPROFILE");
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

    const auto home = environment::get("HOME");
    if (!home.empty()) {
      return std::filesystem::path(home) / "Documents" / "xwechat_files";
    }

    return {};
  }
};

class database_discoverer {
public:
  explicit database_discoverer(std::filesystem::path xwechat_files_root)
    : xwechat_files_root_(std::move(xwechat_files_root)) {}

  std::vector<database_group> discover() const {
    std::vector<database_group> groups;
    if (xwechat_files_root_.empty() || !std::filesystem::is_directory(xwechat_files_root_)) {
      return groups;
    }

    for (const auto& account_entry : std::filesystem::directory_iterator(xwechat_files_root_)) {
      const account_directory account(account_entry.path());
      if (!account.looks_valid()) {
        continue;
      }

      database_group_builder builder(account.path());
      if (!builder.can_build()) {
        continue;
      }

      auto group = builder.build();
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

private:
  std::filesystem::path xwechat_files_root_;
};

} // namespace

std::filesystem::path default_xwechat_files_root() {
  return xwechat_root_locator::locate();
}

std::vector<database_group> discover_databases() {
  return discover_databases(default_xwechat_files_root());
}

std::vector<database_group> discover_databases(const std::filesystem::path& xwechat_files_root) {
  return database_discoverer(xwechat_files_root).discover();
}

std::vector<std::filesystem::path> discover_message_databases() {
  return discover_message_databases(default_xwechat_files_root());
}

std::vector<std::filesystem::path> discover_message_databases(
  const std::filesystem::path& xwechat_files_root) {
  return database_group_collection(discover_databases(xwechat_files_root)).flatten_storage("message");
}

std::vector<std::filesystem::path> discover_sns_databases() {
  return discover_sns_databases(default_xwechat_files_root());
}

std::vector<std::filesystem::path> discover_sns_databases(
  const std::filesystem::path& xwechat_files_root) {
  return database_group_collection(discover_databases(xwechat_files_root)).flatten_storage("sns");
}

std::vector<std::filesystem::path> flatten_databases(const std::vector<database_group>& groups) {
  return database_group_collection(groups).flatten_all();
}

} // namespace ksana::core
