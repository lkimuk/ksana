#include <ksana/core/decryptor.h>
#include <ksana/core/key_validator.h>

#include "database.h"

#include <sqlite3.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ksana::core {

namespace {

class database_decryptor {
public:
  database_decryptor(std::filesystem::path encrypted_path,
    std::filesystem::path output_path,
    const key_type& enc_key)
      : encrypted_path_(std::move(encrypted_path)), output_path_(std::move(output_path)),
        enc_key_(enc_key) {}

  void run() const {
    if (!validate_key(encrypted_path_, enc_key_)) {
      throw std::runtime_error("database key validation failed");
    }

    auto output = open_output_database();
    for (std::size_t index = 0; index < page_count(); ++index) {
      const auto page_number = static_cast<std::uint32_t>(index + 1);
      const page_bytes encrypted_page = read_page(encrypted_path_, page_number);
      const page_bytes decrypted_page = decrypt_page(encrypted_page, enc_key_, page_number);
      write_page(output, decrypted_page);
    }
  }

private:
  std::size_t page_count() const {
    const auto file_size = std::filesystem::file_size(encrypted_path_);
    return static_cast<std::size_t>((file_size + database_page_size - 1) / database_page_size);
  }

  std::ofstream open_output_database() const {
    if (output_path_.has_parent_path()) {
      std::filesystem::create_directories(output_path_.parent_path());
    }

    std::ofstream output(output_path_, std::ios::binary | std::ios::trunc);
    if (!output) {
      throw std::runtime_error("failed to open output database");
    }

    return output;
  }

  static void write_page(std::ofstream& output, const page_bytes& page) {
    output.write(
      reinterpret_cast<const char*>(page.data()), static_cast<std::streamsize>(page.size()));
    if (!output) {
      throw std::runtime_error("failed to write decrypted database page");
    }
  }

  std::filesystem::path encrypted_path_;
  std::filesystem::path output_path_;
  const key_type& enc_key_;
};

std::uint32_t read_be_u32(const std::byte* bytes) {
  return (std::to_integer<std::uint32_t>(bytes[0]) << 24) |
         (std::to_integer<std::uint32_t>(bytes[1]) << 16) |
         (std::to_integer<std::uint32_t>(bytes[2]) << 8) | std::to_integer<std::uint32_t>(bytes[3]);
}

std::uint32_t read_le_u32(const std::byte* bytes) {
  return std::to_integer<std::uint32_t>(bytes[0]) |
         (std::to_integer<std::uint32_t>(bytes[1]) << 8) |
         (std::to_integer<std::uint32_t>(bytes[2]) << 16) |
         (std::to_integer<std::uint32_t>(bytes[3]) << 24);
}

class wal_checkpoint_merger {
public:
  wal_checkpoint_merger(std::filesystem::path encrypted_db_path,
    std::filesystem::path output_db_path,
    const key_type& enc_key)
      : encrypted_db_path_(std::move(encrypted_db_path)),
        output_db_path_(std::move(output_db_path)), enc_key_(enc_key) {}

  database_wal_merge_result run() const {
    database_wal_merge_result result{};
    const auto wal_path = encrypted_db_path_.string() + "-wal";
    if (!std::filesystem::is_regular_file(wal_path) || std::filesystem::file_size(wal_path) == 0) {
      return result;
    }

    result.wal_found = true;

    std::ifstream wal(wal_path, std::ios::binary);
    if (!wal) {
      throw std::runtime_error("failed to open database wal");
    }

    const auto header = parse_header(read_exact_header(wal));
    if (!header.valid) {
      result.wal_skipped = true;
      return result;
    }

    std::fstream output(output_db_path_, std::ios::binary | std::ios::in | std::ios::out);
    if (!output) {
      throw std::runtime_error("failed to open decrypted database for wal merge");
    }

    std::vector<wal_frame> pending;
    auto checksum = header.checksum;
    while (auto frame = read_frame(wal, header, checksum)) {
      if (!frame->valid) {
        result.wal_skipped = true;
        break;
      }

      pending.push_back(std::move(*frame));
      if (pending.back().database_page_count_after_commit == 0) {
        continue;
      }

      apply_transaction(output, pending, pending.back().database_page_count_after_commit);
      result.frames_applied += pending.size();
      ++result.transactions_applied;
      result.wal_applied = true;
      pending.clear();
    }

    return result;
  }

private:
  struct wal_checksum {
    std::uint32_t first = 0;
    std::uint32_t second = 0;
  };

  struct wal_header {
    bool valid = false;
    bool checksum_little_endian = false;
    std::uint32_t salt_first = 0;
    std::uint32_t salt_second = 0;
    wal_checksum checksum{};
  };

  struct wal_frame {
    bool valid = false;
    std::uint32_t page_number = 0;
    std::uint32_t database_page_count_after_commit = 0;
    page_bytes page{};
  };

  static std::array<std::byte, 32> read_exact_header(std::ifstream& wal) {
    std::array<std::byte, 32> header{};
    wal.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
    if (wal.gcount() != static_cast<std::streamsize>(header.size())) {
      throw std::runtime_error("failed to read database wal header");
    }
    return header;
  }

  static std::uint32_t read_checksum_u32(const std::byte* bytes, bool little_endian) {
    return little_endian ? read_le_u32(bytes) : read_be_u32(bytes);
  }

  static wal_checksum checksum_bytes(
    std::span<const std::byte> bytes, bool little_endian, wal_checksum checksum = {}) {
    for (std::size_t offset = 0; offset + 8 <= bytes.size(); offset += 8) {
      const auto first = read_checksum_u32(bytes.data() + offset, little_endian);
      const auto second = read_checksum_u32(bytes.data() + offset + 4, little_endian);
      checksum.first += first + checksum.second;
      checksum.second += second + checksum.first;
    }
    return checksum;
  }

  static wal_header parse_header(const std::array<std::byte, 32>& header) {
    const auto magic = read_be_u32(header.data());
    if (magic != 0x377f0682 && magic != 0x377f0683) {
      return {};
    }

    const auto page_size = read_be_u32(header.data() + 8);
    if (page_size != database_page_size) {
      return {};
    }

    wal_header parsed{};
    parsed.checksum_little_endian = magic == 0x377f0683;
    parsed.salt_first = read_be_u32(header.data() + 16);
    parsed.salt_second = read_be_u32(header.data() + 20);
    parsed.checksum = checksum_bytes(
      std::span<const std::byte>(header.data(), 24), parsed.checksum_little_endian);
    parsed.valid =
      parsed.checksum.first == read_checksum_u32(header.data() + 24, parsed.checksum_little_endian) &&
      parsed.checksum.second == read_checksum_u32(header.data() + 28, parsed.checksum_little_endian);
    return parsed;
  }

  static bool salts_match(
    const std::array<std::byte, 24>& frame_header, const wal_header& header) {
    return read_be_u32(frame_header.data() + 8) == header.salt_first &&
           read_be_u32(frame_header.data() + 12) == header.salt_second;
  }

  static bool checksum_matches(const std::array<std::byte, 24>& frame_header,
    const page_bytes& page,
    const wal_header& header,
    wal_checksum checksum) {
    checksum = checksum_bytes(
      std::span<const std::byte>(frame_header.data(), 8), header.checksum_little_endian, checksum);
    checksum =
      checksum_bytes(std::span<const std::byte>(page.data(), page.size()),
        header.checksum_little_endian,
        checksum);
    return checksum.first ==
             read_checksum_u32(frame_header.data() + 16, header.checksum_little_endian) &&
           checksum.second ==
             read_checksum_u32(frame_header.data() + 20, header.checksum_little_endian);
  }

  static wal_checksum next_checksum(const std::array<std::byte, 24>& frame_header,
    const page_bytes& page,
    const wal_header& header,
    wal_checksum checksum) {
    checksum = checksum_bytes(
      std::span<const std::byte>(frame_header.data(), 8), header.checksum_little_endian, checksum);
    return checksum_bytes(
      std::span<const std::byte>(page.data(), page.size()), header.checksum_little_endian, checksum);
  }

  static std::optional<wal_frame> read_frame(
    std::ifstream& wal, const wal_header& header, wal_checksum& checksum) {
    std::array<std::byte, 24> frame_header{};
    wal.read(reinterpret_cast<char*>(frame_header.data()),
      static_cast<std::streamsize>(frame_header.size()));
    const auto header_bytes = wal.gcount();
    if (header_bytes == 0) {
      return std::nullopt;
    }
    if (header_bytes != static_cast<std::streamsize>(frame_header.size())) {
      return wal_frame{};
    }

    wal_frame frame{};
    frame.page_number = read_be_u32(frame_header.data());
    frame.database_page_count_after_commit = read_be_u32(frame_header.data() + 4);
    if (frame.page_number == 0) {
      return frame;
    }

    wal.read(
      reinterpret_cast<char*>(frame.page.data()), static_cast<std::streamsize>(frame.page.size()));
    if (wal.gcount() != static_cast<std::streamsize>(frame.page.size())) {
      return frame;
    }

    if (!salts_match(frame_header, header) ||
        !checksum_matches(frame_header, frame.page, header, checksum)) {
      return frame;
    }

    checksum = next_checksum(frame_header, frame.page, header, checksum);
    frame.valid = true;
    return frame;
  }

  void apply_transaction(std::fstream& output,
    const std::vector<wal_frame>& frames,
    std::uint32_t database_page_count_after_commit) const {
    for (const auto& frame : frames) {
      const auto decrypted_page = decrypt_page(frame.page, enc_key_, frame.page_number);
      output.seekp(
        static_cast<std::streamoff>((frame.page_number - 1) * database_page_size), std::ios::beg);
      output.write(reinterpret_cast<const char*>(decrypted_page.data()),
        static_cast<std::streamsize>(decrypted_page.size()));
      if (!output) {
        throw std::runtime_error("failed to write decrypted database wal frame");
      }
    }
    output.flush();
    if (!output) {
      throw std::runtime_error("failed to flush decrypted database wal frames");
    }

    std::filesystem::resize_file(output_db_path_,
      static_cast<std::uintmax_t>(database_page_count_after_commit) * database_page_size);
  }

  std::filesystem::path encrypted_db_path_;
  std::filesystem::path output_db_path_;
  const key_type& enc_key_;
};

class sqlite_database_checker {
public:
  explicit sqlite_database_checker(const std::filesystem::path& db_path) {
    sqlite3* handle = nullptr;
    if (sqlite3_open_v2(db_path.string().c_str(), &handle, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK) {
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      return;
    }
    db_.reset(handle);
  }

  bool quick_check_ok() const {
    if (!db_) {
      return false;
    }

    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db_.get(), "pragma quick_check;", -1, &statement, nullptr) !=
        SQLITE_OK) {
      return false;
    }
    statement_handle statement_owner(statement);

    const int step = sqlite3_step(statement_owner.get());
    if (step != SQLITE_ROW || sqlite3_column_count(statement_owner.get()) < 1) {
      return false;
    }

    const auto* text = sqlite3_column_text(statement_owner.get(), 0);
    const auto size = sqlite3_column_bytes(statement_owner.get(), 0);
    return text != nullptr &&
           std::string(reinterpret_cast<const char*>(text), static_cast<std::size_t>(size)) == "ok";
  }

private:
  struct database_deleter {
    void operator()(sqlite3* db) const noexcept { sqlite3_close(db); }
  };

  struct statement_deleter {
    void operator()(sqlite3_stmt* statement) const noexcept { sqlite3_finalize(statement); }
  };

  using database_handle = std::unique_ptr<sqlite3, database_deleter>;
  using statement_handle = std::unique_ptr<sqlite3_stmt, statement_deleter>;

  database_handle db_;
};

bool sqlite_quick_check_ok(const std::filesystem::path& db_path) {
  return sqlite_database_checker(db_path).quick_check_ok();
}

} // namespace

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key) {
  database_decryptor(encrypted_db_path, output_db_path, enc_key).run();
}

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate) {
  decrypt_database(encrypted_db_path, output_db_path, candidate.enc_key);
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key) {
  decrypt_database(encrypted_db_path, output_db_path, enc_key);
  auto result = wal_checkpoint_merger(encrypted_db_path, output_db_path, enc_key).run();
  if (result.wal_applied && !sqlite_quick_check_ok(output_db_path)) {
    decrypt_database(encrypted_db_path, output_db_path, enc_key);
    result.wal_applied = false;
    result.wal_rolled_back = true;
    result.frames_applied = 0;
    result.transactions_applied = 0;
  }
  return result;
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate) {
  return decrypt_database_with_wal(encrypted_db_path, output_db_path, candidate.enc_key);
}

} // namespace ksana::core
