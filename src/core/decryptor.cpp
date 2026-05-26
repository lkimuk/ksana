#include <ksana/core/decryptor.h>
#include <ksana/core/key_validator.h>

#include "database.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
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

    const auto header = read_header(wal);
    validate_header(header);

    std::fstream output(output_db_path_, std::ios::binary | std::ios::in | std::ios::out);
    if (!output) {
      throw std::runtime_error("failed to open decrypted database for wal merge");
    }

    std::vector<wal_frame> pending;
    while (auto frame = read_frame(wal)) {
      pending.push_back(std::move(*frame));
      if (pending.back().database_page_count_after_commit == 0) {
        continue;
      }

      apply_transaction(output, pending, pending.back().database_page_count_after_commit);
      result.frames_applied += pending.size();
      ++result.transactions_applied;
      pending.clear();
    }

    return result;
  }

private:
  struct wal_frame {
    std::uint32_t page_number = 0;
    std::uint32_t database_page_count_after_commit = 0;
    page_bytes page{};
  };

  static std::array<std::byte, 32> read_header(std::ifstream& wal) {
    std::array<std::byte, 32> header{};
    wal.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
    if (wal.gcount() != static_cast<std::streamsize>(header.size())) {
      throw std::runtime_error("failed to read database wal header");
    }
    return header;
  }

  static void validate_header(const std::array<std::byte, 32>& header) {
    const auto magic = read_be_u32(header.data());
    if (magic != 0x377f0682 && magic != 0x377f0683) {
      throw std::runtime_error("unsupported database wal magic");
    }

    const auto page_size = read_be_u32(header.data() + 8);
    if (page_size != database_page_size) {
      throw std::runtime_error("unsupported database wal page size");
    }
  }

  static std::optional<wal_frame> read_frame(std::ifstream& wal) {
    std::array<std::byte, 24> frame_header{};
    wal.read(reinterpret_cast<char*>(frame_header.data()),
      static_cast<std::streamsize>(frame_header.size()));
    const auto header_bytes = wal.gcount();
    if (header_bytes == 0) {
      return std::nullopt;
    }
    if (header_bytes != static_cast<std::streamsize>(frame_header.size())) {
      throw std::runtime_error("truncated database wal frame header");
    }

    wal_frame frame{};
    frame.page_number = read_be_u32(frame_header.data());
    frame.database_page_count_after_commit = read_be_u32(frame_header.data() + 4);
    if (frame.page_number == 0) {
      throw std::runtime_error("invalid database wal frame page number");
    }

    wal.read(
      reinterpret_cast<char*>(frame.page.data()), static_cast<std::streamsize>(frame.page.size()));
    if (wal.gcount() != static_cast<std::streamsize>(frame.page.size())) {
      throw std::runtime_error("truncated database wal frame page");
    }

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
  return wal_checkpoint_merger(encrypted_db_path, output_db_path, enc_key).run();
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate) {
  return decrypt_database_with_wal(encrypted_db_path, output_db_path, candidate.enc_key);
}

} // namespace ksana::core
