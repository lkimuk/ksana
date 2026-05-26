#include <ksana/ksana.h>

#include "example_support.h"

#include <filesystem>
#include <iostream>
#include <optional>
#include <vector>

namespace {

std::vector<ksana::core::image_message_resource> load_messages(
  const std::filesystem::path& message_resource_db) {
  const std::string sql = "select i.message_local_id, coalesce(s.user_name,''), hex(i.packed_info) "
                          "from MessageResourceInfo i "
                          "left join SenderName2Id s on s.rowid = i.sender_id "
                          "where length(i.packed_info) > 0;";
  std::vector<ksana::core::image_message_resource> messages;
  const ksana::examples::sqlite_database sqlite(message_resource_db);
  const auto rows = sqlite.rows(sql);
  for (const auto& parts : rows) {
    if (parts.size() < 3) {
      continue;
    }

    auto packed_info = ksana::examples::hex_codec::bytes(parts[2]);
    if (!packed_info) {
      continue;
    }

    ksana::core::image_message_resource message{};
    message.message_local_id = std::stoll(parts[0]);
    message.username = parts[1];
    message.packed_info = std::move(*packed_info);
    messages.push_back(std::move(message));
  }

  return messages;
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 4) {
    std::cerr << "usage: recover_images <message_resource.sqlite> <attach-root> <output-dir> "
                 "[v2-aes-key]\n";
    return 2;
  }

  ksana::core::image_recovery_options options{};
  options.attach_root = argv[2];
  options.output_dir = argv[3];
  if (argc >= 5) {
    options.v2_aes_key = ksana::examples::aes_key_parser::parse(argv[4]);
    if (!options.v2_aes_key) {
      std::cerr << "invalid v2 aes key: expected 16 ascii chars or 32 hex chars\n";
      return 2;
    }
  }

  const auto messages = load_messages(argv[1]);
  const auto results = ksana::core::recover_images(messages, options);

  std::size_t found = 0;
  std::size_t decrypted = 0;
  for (const auto& result : results) {
    if (result.resource) {
      ++found;
    }
    if (result.decrypted) {
      ++decrypted;
    }
  }

  std::cout << "messages: " << messages.size() << '\n';
  std::cout << "image refs: " << results.size() << '\n';
  std::cout << "resources found: " << found << '\n';
  std::cout << "decrypted: " << decrypted << '\n';

  for (const auto& result : results) {
    if (!result.resource && !result.decrypted) {
      continue;
    }

    std::cout << "  local_id=" << result.message_local_id << " md5=" << result.image_md5;
    if (result.resource) {
      std::cout << " resource=" << result.resource->path.string();
    }
    if (result.decrypted) {
      std::cout << " output=" << result.decrypted->output_path.string();
    }
    if (!result.error.empty()) {
      std::cout << " error=" << result.error;
    }
    std::cout << '\n';
  }

  return found == 0 ? 1 : 0;
}
