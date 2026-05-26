#ifndef KSANA_EXAMPLES_EXAMPLE_SUPPORT_H
#define KSANA_EXAMPLES_EXAMPLE_SUPPORT_H

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <sqlite3.h>

namespace ksana::examples {

class number_parser {
public:
  static std::optional<unsigned int> unsigned_int(
    std::string_view text, int base = 10, unsigned int max = ~0u) {
    unsigned int value = 0;
    const auto* begin = text.data();
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, value, base);
    if (result.ec != std::errc {} || result.ptr != end || value > max) {
      return std::nullopt;
    }
    return value;
  }

  template <typename Number>
  static Number or_value(std::string_view text, Number fallback) {
    Number value {};
    const auto* begin = text.data();
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, value);
    return result.ec == std::errc {} ? value : fallback;
  }
};

class hex_codec {
public:
  static std::optional<std::byte> byte(std::string_view text) {
    if (text.size() != 2) {
      return std::nullopt;
    }

    const auto value = number_parser::unsigned_int(text, 16, 0xff);
    if (!value) {
      return std::nullopt;
    }
    return std::byte { static_cast<unsigned char>(*value) };
  }

  static std::optional<std::vector<std::byte>> bytes(std::string_view hex) {
    if (hex.size() % 2 != 0) {
      return std::nullopt;
    }

    std::vector<std::byte> output;
    output.reserve(hex.size() / 2);
    for (std::size_t index = 0; index < hex.size(); index += 2) {
      auto parsed_byte = byte(hex.substr(index, 2));
      if (!parsed_byte) {
        return std::nullopt;
      }
      output.push_back(*parsed_byte);
    }
    return output;
  }

  static std::string text(std::string_view hex) {
    const auto parsed_bytes = bytes(hex);
    if (!parsed_bytes) {
      return {};
    }

    std::string output;
    output.reserve(parsed_bytes->size());
    for (const auto parsed_byte : *parsed_bytes) {
      const auto value = std::to_integer<unsigned char>(parsed_byte);
      if (value != 0) {
        output.push_back(static_cast<char>(value));
      }
    }
    return output;
  }

  static std::string text(const std::vector<std::byte>& bytes) {
    std::string output;
    output.reserve(bytes.size() * 2);
    for (const auto byte_value : bytes) {
      output += std::format("{:02x}", std::to_integer<unsigned int>(byte_value));
    }
    return output;
  }
};

class aes_key_parser {
public:
  static std::optional<std::vector<std::byte>> parse(std::string_view text) {
    if (text.size() == 16) {
      std::vector<std::byte> key;
      key.reserve(16);
      for (const char value : text) {
        key.push_back(std::byte { static_cast<unsigned char>(value) });
      }
      return key;
    }

    if (text.size() == 32) {
      return hex_codec::bytes(text);
    }

    return std::nullopt;
  }
};

class sqlite_database {
public:
  explicit sqlite_database(const std::filesystem::path& db_path) {
    sqlite3* handle = nullptr;
    if (sqlite3_open_v2(db_path.string().c_str(), &handle, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK) {
      std::string message = handle != nullptr ? sqlite3_errmsg(handle) : "failed to open sqlite";
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      throw std::runtime_error(message);
    }
    db_.reset(handle);
  }

  sqlite_database(const sqlite_database&) = delete;
  sqlite_database& operator=(const sqlite_database&) = delete;

  sqlite_database(sqlite_database&&) noexcept = default;

  sqlite_database& operator=(sqlite_database&&) noexcept = default;

  ~sqlite_database() = default;

  std::vector<std::vector<std::string>> rows(const std::string& sql) const {
    sqlite_statement statement(*db_, sql);
    return statement.rows();
  }

private:
  struct database_deleter {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
  };

  using database_handle = std::unique_ptr<sqlite3, database_deleter>;

  class sqlite_statement {
  public:
    sqlite_statement(sqlite3& db, const std::string& sql) : db_(db) {
      sqlite3_stmt* statement = nullptr;
      if (sqlite3_prepare_v2(&db_, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(&db_));
      }
      statement_.reset(statement);
    }

    sqlite_statement(const sqlite_statement&) = delete;
    sqlite_statement& operator=(const sqlite_statement&) = delete;

    ~sqlite_statement() = default;

    std::vector<std::vector<std::string>> rows() {
      std::vector<std::vector<std::string>> result;
      while (true) {
        const int step = sqlite3_step(statement_.get());
        if (step == SQLITE_DONE) {
          return result;
        }
        if (step != SQLITE_ROW) {
          throw std::runtime_error(sqlite3_errmsg(&db_));
        }

        std::vector<std::string> row;
        const int column_count = sqlite3_column_count(statement_.get());
        row.reserve(static_cast<std::size_t>(column_count));
        for (int column = 0; column < column_count; ++column) {
          row.push_back(column_text(column));
        }
        result.push_back(std::move(row));
      }
    }

  private:
    std::string column_text(int column) const {
      const auto* text = sqlite3_column_text(statement_.get(), column);
      const auto size = sqlite3_column_bytes(statement_.get(), column);
      if (text == nullptr || size <= 0) {
        return {};
      }
      return std::string(reinterpret_cast<const char*>(text), static_cast<std::size_t>(size));
    }

    struct statement_deleter {
      void operator()(sqlite3_stmt* statement) const noexcept { sqlite3_finalize(statement); }
    };

    sqlite3& db_;
    std::unique_ptr<sqlite3_stmt, statement_deleter> statement_;
  };

  database_handle db_;
};

} // namespace ksana::examples

#endif // KSANA_EXAMPLES_EXAMPLE_SUPPORT_H
