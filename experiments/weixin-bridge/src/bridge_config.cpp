#include "bridge_config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string_view>

#include <windows.h>

namespace ksana::bridge {
namespace {

std::string trim(std::string_view value) {
  const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char byte) {
    return std::isspace(byte) != 0;
  });
  const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char byte) {
    return std::isspace(byte) != 0;
  }).base();
  if (first >= last) {
    return {};
  }
  return std::string(first, last);
}

std::wstring utf8_to_wide(std::string_view value) {
  if (value.empty()) {
    return {};
  }
  const int size = MultiByteToWideChar(
    CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
  if (size <= 0) {
    throw std::runtime_error("configuration contains invalid UTF-8");
  }
  std::wstring result(static_cast<std::size_t>(size), L'\0');
  MultiByteToWideChar(CP_UTF8,
    MB_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    result.data(),
    size);
  return result;
}

std::filesystem::path utf8_path(std::string_view value) {
  return std::filesystem::path(utf8_to_wide(value));
}

bool parse_bool(std::string_view value, std::string_view key) {
  std::string normalized(value);
  std::ranges::transform(normalized, normalized.begin(), [](unsigned char byte) {
    return static_cast<char>(std::tolower(byte));
  });
  if (normalized == "true" || normalized == "1" || normalized == "yes") {
    return true;
  }
  if (normalized == "false" || normalized == "0" || normalized == "no") {
    return false;
  }
  throw std::runtime_error("invalid boolean for " + std::string(key));
}

int parse_positive_int(std::string_view value, std::string_view key) {
  try {
    const int parsed = std::stoi(std::string(value));
    if (parsed <= 0) {
      throw std::runtime_error("not positive");
    }
    return parsed;
  }
  catch (const std::exception&) {
    throw std::runtime_error("invalid positive integer for " + std::string(key));
  }
}

void validate(const bridge_config& config) {
  if (config.message_databases.empty()) {
    throw std::runtime_error("configuration requires at least one message_db");
  }
  if (config.key_cache.empty() || config.work_dir.empty()) {
    throw std::runtime_error("configuration requires key_cache and work_dir");
  }
  if (config.self_username.empty()) {
    throw std::runtime_error("configuration requires self_username");
  }
  if (config.room_a.empty() || config.room_b.empty() || config.room_a == config.room_b) {
    throw std::runtime_error("room_a and room_b must be non-empty and different");
  }
  if (!config.room_a.ends_with("@chatroom") || !config.room_b.ends_with("@chatroom")) {
    throw std::runtime_error("room_a and room_b must be exact @chatroom usernames");
  }
  if (!config.pipe_name.starts_with(LR"(\\.\pipe\)")) {
    throw std::runtime_error("pipe_name must be a local Windows named pipe");
  }
}

} // namespace

bridge_config load_bridge_config(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open bridge configuration: " + path.string());
  }

  bridge_config config;
  std::string line;
  std::size_t line_number = 0;
  while (std::getline(input, line)) {
    ++line_number;
    if (line_number == 1 && line.starts_with("\xef\xbb\xbf")) {
      line.erase(0, 3);
    }
    const auto cleaned = trim(line);
    if (cleaned.empty() || cleaned.starts_with('#')) {
      continue;
    }

    const auto separator = cleaned.find('=');
    if (separator == std::string::npos) {
      throw std::runtime_error(
        "invalid configuration line " + std::to_string(line_number) + ": missing '='");
    }
    const auto key = trim(std::string_view(cleaned).substr(0, separator));
    const auto value = trim(std::string_view(cleaned).substr(separator + 1));

    if (key == "message_db") {
      config.message_databases.push_back(utf8_path(value));
    } else if (key == "key_cache") {
      config.key_cache = utf8_path(value);
    } else if (key == "work_dir") {
      config.work_dir = utf8_path(value);
    } else if (key == "self_username") {
      config.self_username = value;
    } else if (key == "room_a") {
      config.room_a = value;
    } else if (key == "room_b") {
      config.room_b = value;
    } else if (key == "room_a_label") {
      config.room_a_label = value;
    } else if (key == "room_b_label") {
      config.room_b_label = value;
    } else if (key == "pipe_name") {
      config.pipe_name = utf8_to_wide(value);
    } else if (key == "poll_ms") {
      config.poll_ms = parse_positive_int(value, key);
    } else if (key == "receive_debounce_ms") {
      config.receive_debounce_ms = parse_positive_int(value, key);
    } else if (key == "receive_rescan_ms") {
      config.receive_rescan_ms = parse_positive_int(value, key);
    } else if (key == "dry_run") {
      config.dry_run = parse_bool(value, key);
    } else if (key == "once") {
      config.once = parse_bool(value, key);
    } else {
      throw std::runtime_error(
        "unknown configuration key on line " + std::to_string(line_number) + ": " + key);
    }
  }

  validate(config);
  return config;
}

} // namespace ksana::bridge
