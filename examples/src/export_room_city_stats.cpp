#include <ksana/ksana.h>

#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

std::string json_escape(std::string_view text) {
  std::string output;
  output.reserve(text.size() + 8);
  for (const unsigned char value : text) {
    switch (value) {
    case '\\':
      output += "\\\\";
      break;
    case '"':
      output += "\\\"";
      break;
    case '\b':
      output += "\\b";
      break;
    case '\f':
      output += "\\f";
      break;
    case '\n':
      output += "\\n";
      break;
    case '\r':
      output += "\\r";
      break;
    case '\t':
      output += "\\t";
      break;
    default:
      if (value < 0x20) {
        constexpr char digits[] = "0123456789abcdef";
        output += "\\u00";
        output.push_back(digits[value >> 4]);
        output.push_back(digits[value & 0xf]);
      }
      else {
        output.push_back(static_cast<char>(value));
      }
      break;
    }
  }
  return output;
}

void write_json_string(std::ostream& output, std::string_view key, std::string_view value) {
  output << '"' << key << "\":\"" << json_escape(value) << '"';
}

void write_json_number(std::ostream& output, std::string_view key, std::int64_t value) {
  output << '"' << key << "\":" << value;
}

void write_city_stat_json(
  std::ostream& output, const ksana::core::chat_room_member_city_stat& stat) {
  output << '{';
  write_json_string(output, "province", stat.province);
  output << ',';
  write_json_string(output, "city", stat.city);
  output << ',';
  write_json_number(output, "member_count", static_cast<std::int64_t>(stat.member_count));
  output << "}\n";
}

std::optional<ksana::core::chat_room_member_city_stat_options> parse_args(int argc, char** argv) {
  if (argc < 2) {
    return std::nullopt;
  }

  ksana::core::chat_room_member_city_stat_options options;
  options.members.contacts_db_path = std::filesystem::path(argv[1]);
  for (int index = 2; index < argc; ++index) {
    const std::string_view arg = argv[index];
    if (arg == "--room") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.members.room_username = std::string(argv[++index]);
      continue;
    }
    if (arg == "--room-name") {
      if (index + 1 >= argc) {
        return std::nullopt;
      }
      options.members.room_display_name = std::string(argv[++index]);
      continue;
    }
    if (arg == "--known-only") {
      options.include_unknown_location = false;
      continue;
    }
    return std::nullopt;
  }
  return options;
}

} // namespace

int main(int argc, char** argv) {
  const auto options = parse_args(argc, argv);
  if (!options) {
    std::cerr << "usage: export_room_city_stats <contact.sqlite> "
                 "[--room <room-username>] [--room-name <display-name>] [--known-only]\n";
    return 2;
  }

  try {
    for (const auto& stat : ksana::core::summarize_chat_room_member_cities(*options)) {
      write_city_stat_json(std::cout, stat);
    }
  }
  catch (const std::exception& error) {
    std::cerr << "export_room_city_stats failed: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
