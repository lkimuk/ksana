#include <ksana/ksana.h>

#include <array>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace {

std::vector<std::string> split_tab(const std::string& line) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (start <= line.size()) {
    const auto end = line.find('\t', start);
    if (end == std::string::npos) {
      parts.push_back(line.substr(start));
      break;
    }
    parts.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}

std::optional<std::byte> parse_hex_byte(std::string_view text) {
  if (text.size() != 2) {
    return std::nullopt;
  }

  unsigned int value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value, 16);
  if (result.ec != std::errc{} || result.ptr != end || value > 0xff) {
    return std::nullopt;
  }

  return std::byte{static_cast<unsigned char>(value)};
}

std::optional<std::vector<std::byte>> hex_to_bytes(std::string_view hex) {
  if (hex.size() % 2 != 0) {
    return std::nullopt;
  }

  std::vector<std::byte> bytes;
  bytes.reserve(hex.size() / 2);
  for (std::size_t index = 0; index < hex.size(); index += 2) {
    auto byte = parse_hex_byte(hex.substr(index, 2));
    if (!byte) {
      return std::nullopt;
    }
    bytes.push_back(*byte);
  }
  return bytes;
}

std::optional<std::vector<std::byte>> parse_aes_key(std::string_view text) {
  if (text.size() == 16) {
    std::vector<std::byte> key;
    key.reserve(16);
    for (const char value : text) {
      key.push_back(std::byte{static_cast<unsigned char>(value)});
    }
    return key;
  }

  if (text.size() == 32) {
    return hex_to_bytes(text);
  }

  return std::nullopt;
}

std::filesystem::path sqlite3_path() {
  const std::filesystem::path bundled{"D:\\softwares\\sqlite3\\sqlite3.exe"};
  if (std::filesystem::exists(bundled)) {
    return bundled;
  }
  return "sqlite3";
}

std::vector<ksana::core::image_message_resource> load_messages(
  const std::filesystem::path& message_resource_db) {
  const std::string sql = "select i.message_local_id, coalesce(s.user_name,''), hex(i.packed_info) "
                          "from MessageResourceInfo i "
                          "left join SenderName2Id s on s.rowid = i.sender_id "
                          "where length(i.packed_info) > 0;";
  const auto sql_path = std::filesystem::temp_directory_path() / "ksana_recover_images.sql";
  {
    std::ofstream sql_file(sql_path, std::ios::binary | std::ios::trunc);
    sql_file << sql;
  }

  const auto command = "cmd /c \"\"" + sqlite3_path().string() + "\" -tabs -noheader \"" +
                       message_resource_db.string() + "\" < \"" + sql_path.string() + "\"\"";

  FILE* pipe = popen(command.c_str(), "r");
  if (pipe == nullptr) {
    throw std::runtime_error("failed to run sqlite3");
  }

  std::vector<ksana::core::image_message_resource> messages;
  std::array<char, 8192> buffer{};
  while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
    std::string line(buffer.data());
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
      line.pop_back();
    }

    const auto parts = split_tab(line);
    if (parts.size() < 3) {
      continue;
    }

    auto packed_info = hex_to_bytes(parts[2]);
    if (!packed_info) {
      continue;
    }

    ksana::core::image_message_resource message{};
    message.message_local_id = std::stoll(parts[0]);
    message.username = parts[1];
    message.packed_info = std::move(*packed_info);
    messages.push_back(std::move(message));
  }

  pclose(pipe);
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
    options.v2_aes_key = parse_aes_key(argv[4]);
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
