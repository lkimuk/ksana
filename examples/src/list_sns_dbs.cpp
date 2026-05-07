#include <ksana/ksana.h>

#include <iostream>

int main() {
  const auto root = ksana::core::default_xwechat_files_root();
  const auto dbs = ksana::core::discover_sns_databases();

  std::cout << "root: " << root.string() << '\n';
  std::cout << "sns dbs: " << dbs.size() << '\n';
  for (const auto& db : dbs) {
    std::cout << "  " << db.string() << '\n';
  }

  return dbs.empty() ? 1 : 0;
}
