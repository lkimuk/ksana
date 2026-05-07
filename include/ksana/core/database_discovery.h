#ifndef KSANA_CORE_DATABASE_DISCOVERY_H
#define KSANA_CORE_DATABASE_DISCOVERY_H

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace ksana::core {

struct database_group {
  std::filesystem::path account_root;
  std::filesystem::path db_storage_root;
  std::string account_id;
  std::map<std::string, std::vector<std::filesystem::path>> databases_by_storage;
};

std::filesystem::path default_xwechat_files_root();

std::vector<database_group> discover_databases();
std::vector<database_group> discover_databases(const std::filesystem::path& xwechat_files_root);

std::vector<std::filesystem::path> discover_message_databases();
std::vector<std::filesystem::path> discover_message_databases(
  const std::filesystem::path& xwechat_files_root);

std::vector<std::filesystem::path> discover_sns_databases();
std::vector<std::filesystem::path> discover_sns_databases(
  const std::filesystem::path& xwechat_files_root);

std::vector<std::filesystem::path> flatten_databases(const std::vector<database_group>& groups);

} // namespace ksana::core

#endif // KSANA_CORE_DATABASE_DISCOVERY_H
