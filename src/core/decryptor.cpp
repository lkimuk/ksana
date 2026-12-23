#include <ksana/core/decryptor.h>
#include <ksana/core/key_validator.h>
#include <ksana/core/parallel.h>

#include "database.h"
#include "file_staging.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ksana::core {

namespace {

constexpr std::size_t decryption_chunk_pages = 256;
constexpr std::size_t max_io_buffer_pages = 4096;

bool is_cancelled(const cancellation_token* token) noexcept {
  return token != nullptr && token->is_requested();
}

void throw_if_cancelled(const cancellation_token* token) {
  if (is_cancelled(token)) {
    throw operation_cancelled();
  }
}

class database_decryptor {
public:
  database_decryptor(std::filesystem::path encrypted_path,
    std::filesystem::path output_path,
    const key_type& enc_key,
    database_decrypt_failure* failure = nullptr)
      : encrypted_path_(std::move(encrypted_path)), output_path_(std::move(output_path)),
        enc_key_(enc_key), failure_(failure) {}

  void run(const database_decrypt_options& options) {
    throw_if_cancelled(options.cancel);
    if (!validate_key(encrypted_path_, enc_key_)) {
      fail(database_decrypt_failure::verification_failed, "database key validation failed");
    }
    options_ = &options;
    std::error_code size_error;
    const auto bytes = std::filesystem::file_size(encrypted_path_, size_error);
    if (size_error) {
      fail(database_decrypt_failure::input_invalid, "failed to read database size");
    }
    if (!bytes || bytes % database_page_size != 0) {
      fail(database_decrypt_failure::input_invalid, "incomplete database file");
    }
    total_pages_ = static_cast<std::size_t>(bytes / database_page_size);
    pages_done_ = 0;
    {
      std::ofstream output(output_path_, std::ios::binary | std::ios::trunc);
      if (!output) {
        fail(database_decrypt_failure::write_failed, "failed to open output database");
      }
    }
    const auto chunk_count = (total_pages_ + decryption_chunk_pages - 1) / decryption_chunk_pages;
    const auto workers = resolve_parallel_workers(options.max_workers, chunk_count, 2);
    if (workers <= 1) {
      decrypt_range(0, total_pages_);
      return;
    }
    parallel_for(chunk_count,
      workers,
      [this](std::size_t chunk) {
        decrypt_range(chunk * decryption_chunk_pages,
          std::min(total_pages_, (chunk + 1) * decryption_chunk_pages));
      },
      options.cancel);
  }

private:
  // Records a stable category before throwing, follows the default runtime_error path.
  [[noreturn]] void fail(database_decrypt_failure category, const char* message) const {
    if (failure_ != nullptr) {
      *failure_ = category;
    }
    throw std::runtime_error(message);
  }

  std::size_t io_buffer_pages() const noexcept {
    const auto bytes = options_ != nullptr ? options_->io_buffer_bytes : 0;
    const auto pages = std::max<std::size_t>(bytes / database_page_size, 1);
    return std::min(pages, max_io_buffer_pages);
  }

  void report_progress(std::size_t completed_pages) {
    if (options_ == nullptr || !options_->on_progress) {
      return;
    }
    // Serializing the callback keeps the cumulative counts monotonic even
    // when several page workers finish buffers at the same time.
    std::lock_guard lock(progress_mutex_);
    pages_done_ += completed_pages;
    options_->on_progress(pages_done_, total_pages_);
  }

  // Each call owns its file handles, buffers and cipher context, so disjoint
  // page ranges can be decrypted concurrently without shared state. Pages are
  // read and written in whole buffer-sized batches instead of one by one.
  void decrypt_range(std::size_t first, std::size_t last) {
    if (first >= last) {
      return;
    }

    std::ifstream input(encrypted_path_, std::ios::binary);
    if (!input) {
      fail(database_decrypt_failure::input_invalid, "failed to open database");
    }
    input.seekg(static_cast<std::streamoff>(first * database_page_size));
    if (!input) {
      fail(database_decrypt_failure::input_invalid, "failed to read database page");
    }

    std::fstream output(output_path_, std::ios::binary | std::ios::in | std::ios::out);
    if (!output) {
      fail(database_decrypt_failure::write_failed, "failed to open output database");
    }
    output.seekp(static_cast<std::streamoff>(first * database_page_size), std::ios::beg);
    if (!output) {
      fail(database_decrypt_failure::write_failed, "failed to write decrypted database page");
    }

    const auto buffer_pages = io_buffer_pages();
    std::vector<std::byte> encrypted_buffer(buffer_pages * database_page_size);
    std::vector<std::byte> decrypted_buffer(buffer_pages * database_page_size);
    page_decryptor decryptor(enc_key_);

    for (std::size_t index = first; index < last;) {
      throw_if_cancelled(options_->cancel);
      const auto batch = std::min(buffer_pages, last - index);
      const auto batch_bytes = batch * database_page_size;
      input.read(reinterpret_cast<char*>(encrypted_buffer.data()),
        static_cast<std::streamsize>(batch_bytes));
      if (input.gcount() != static_cast<std::streamsize>(batch_bytes)) {
        fail(database_decrypt_failure::input_invalid, "failed to read database page");
      }

      for (std::size_t page = 0; page < batch; ++page) {
        page_bytes encrypted_page {};
        std::memcpy(encrypted_page.data(),
          encrypted_buffer.data() + page * database_page_size,
          database_page_size);
        const auto decrypted_page = decryptor.decrypt(encrypted_page,
          static_cast<std::uint32_t>(index + page + 1));
        std::memcpy(decrypted_buffer.data() + page * database_page_size,
          decrypted_page.data(),
          database_page_size);
      }

      output.write(reinterpret_cast<const char*>(decrypted_buffer.data()),
        static_cast<std::streamsize>(batch_bytes));
      if (!output) {
        fail(database_decrypt_failure::write_failed, "failed to write decrypted database page");
      }
      index += batch;
      report_progress(batch);
    }
    output.flush();
    if (!output) {
      fail(database_decrypt_failure::write_failed, "failed to write decrypted database page");
    }
  }

  std::filesystem::path encrypted_path_;
  std::filesystem::path output_path_;
  const key_type& enc_key_;
  database_decrypt_failure* failure_ = nullptr;
  const database_decrypt_options* options_ = nullptr;
  std::size_t total_pages_ = 0;
  std::size_t pages_done_ = 0;
  std::mutex progress_mutex_;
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

  database_wal_merge_result run(const cancellation_token* cancel) const {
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
    page_decryptor decryptor(enc_key_);
    auto checksum = header.checksum;
    while (auto frame = read_frame(wal, header, checksum)) {
      throw_if_cancelled(cancel);
      if (!frame->valid) {
        result.wal_skipped = true;
        break;
      }

      pending.push_back(std::move(*frame));
      if (pending.back().database_page_count_after_commit == 0) {
        continue;
      }

      apply_transaction(output, pending, pending.back().database_page_count_after_commit, decryptor);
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
    std::uint32_t database_page_count_after_commit,
    page_decryptor& decryptor) const {
    for (const auto& frame : frames) {
      const auto decrypted_page = decryptor.decrypt(frame.page, frame.page_number);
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
  sqlite_database_checker(const std::filesystem::path& db_path, const cancellation_token* cancel) {
    sqlite3* handle = nullptr;
    if (sqlite3_open_v2(db_path.string().c_str(), &handle, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK) {
      if (handle != nullptr) {
        sqlite3_close(handle);
      }
      return;
    }
    db_.reset(handle);
    if (cancel != nullptr) {
      sqlite3_progress_handler(db_.get(),
        1000,
        [](void* context) -> int {
          return static_cast<const cancellation_token*>(context)->is_requested() ? 1 : 0;
        },
        const_cast<cancellation_token*>(cancel));
    }
  }

  // Sets interrupted when quick_check stopped because of cancellation.
  bool quick_check_ok(bool& interrupted) const {
    interrupted = false;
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
    if (step != SQLITE_ROW) {
      interrupted = sqlite3_errcode(db_.get()) == SQLITE_INTERRUPT;
      return false;
    }
    if (sqlite3_column_count(statement_owner.get()) < 1) {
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

bool sqlite_quick_check_ok(
  const std::filesystem::path& db_path, const cancellation_token* cancel, bool& interrupted) {
  return sqlite_database_checker(db_path, cancel).quick_check_ok(interrupted);
}

detail::file_plan make_plan(const std::vector<database_decrypt_target>& targets) {
  detail::file_plan plan;
  for (const auto& target : targets) {
    plan.add_input(target.encrypted_db_path);
    for (const auto* suffix : {"-wal", "-shm", "-journal"}) {
      auto sidecar = target.encrypted_db_path;
      plan.add_input(sidecar += suffix);
      auto reserved = target.output_db_path;
      plan.add_output(reserved += suffix);
    }
    plan.add_output(target.output_db_path);
  }
  plan.validate();
  return plan;
}

std::vector<std::filesystem::path> reserved_output_paths(const database_decrypt_target& target) {
  std::vector<std::filesystem::path> paths{target.output_db_path};
  for (const auto* suffix : {"-wal", "-shm", "-journal"}) {
    auto reserved = target.output_db_path;
    reserved += suffix;
    paths.push_back(std::move(reserved));
  }
  return paths;
}

database_wal_merge_result write_output(const std::filesystem::path& source,
  const std::filesystem::path& destination,
  const key_type& key,
  const database_decrypt_options& options,
  bool include_wal,
  database_decrypt_failure* failure = nullptr) {
  throw_if_cancelled(options.cancel);
  detail::staged_file output(destination);
  database_decryptor writer(source, output.path(), key, failure);
  writer.run(options);
  throw_if_cancelled(options.cancel);
  database_wal_merge_result result;
  if (include_wal) {
    result = wal_checkpoint_merger(source, output.path(), key).run(options.cancel);
    if (result.wal_applied) {
      throw_if_cancelled(options.cancel);
      bool interrupted = false;
      const bool ok = sqlite_quick_check_ok(output.path(), options.cancel, interrupted);
      if (interrupted) {
        throw operation_cancelled();
      }
      if (!ok) {
        throw_if_cancelled(options.cancel);
        auto rollback_options = options;
        rollback_options.on_progress = nullptr;
        writer.run(rollback_options);
        result.wal_applied = false;
        result.wal_rolled_back = true;
        result.frames_applied = 0;
        result.transactions_applied = 0;
      }
    }
  }
  throw_if_cancelled(options.cancel);
  output.publish();
  return result;
}

} // namespace

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key) {
  decrypt_database(encrypted_db_path, output_db_path, enc_key, {});
}

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key,
  const database_decrypt_options& options) {
  auto plan = make_plan({{encrypted_db_path, output_db_path}});
  auto locks = plan.lock_outputs();
  write_output(encrypted_db_path, output_db_path, enc_key, options, false);
}

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate) {
  decrypt_database(encrypted_db_path, output_db_path, candidate.enc_key);
}

void decrypt_database(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate,
  const database_decrypt_options& options) {
  decrypt_database(encrypted_db_path, output_db_path, candidate.enc_key, options);
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key) {
  return decrypt_database_with_wal(encrypted_db_path, output_db_path, enc_key, {});
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_type& enc_key,
  const database_decrypt_options& options) {
  auto plan = make_plan({{encrypted_db_path, output_db_path}});
  auto locks = plan.lock_outputs();
  return write_output(encrypted_db_path, output_db_path, enc_key, options, true);
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate) {
  return decrypt_database_with_wal(encrypted_db_path, output_db_path, candidate.enc_key);
}

database_wal_merge_result decrypt_database_with_wal(const std::filesystem::path& encrypted_db_path,
  const std::filesystem::path& output_db_path,
  const key_candidate& candidate,
  const database_decrypt_options& options) {
  return decrypt_database_with_wal(encrypted_db_path, output_db_path, candidate.enc_key, options);
}

database_decrypt_batch_result decrypt_database_batch(
  const std::vector<database_decrypt_target>& targets,
  const std::vector<key_candidate>& candidates,
  const database_decrypt_batch_options& options) {
  database_decrypt_batch_result batch;
  batch.targets.resize(targets.size());
  if (targets.empty()) {
    return batch;
  }

  make_plan(targets);
  std::size_t total_pages = 0;
  for (std::size_t index = 0; index < targets.size(); ++index) {
    std::error_code error;
    const auto size = std::filesystem::file_size(targets[index].encrypted_db_path, error);
    if (!error) {
      total_pages += static_cast<std::size_t>(size / database_page_size);
    }
  }

  const bool page_parallel_single =
    targets.size() == 1 && options.parallelize_pages_within_target;
  const auto target_workers = page_parallel_single
      ? std::size_t { 1 }
      : resolve_parallel_workers(options.max_workers, targets.size(), 2);

  std::mutex progress_mutex;
  std::size_t completed_pages = 0;
  std::vector<std::size_t> reported_pages(targets.size(), 0);
  // Adds newly accounted pages for a target and reports the aggregated total.
  const auto advance_pages = [&](std::size_t index, std::size_t accounted_pages) {
    std::lock_guard page_lock(progress_mutex);
    if (accounted_pages <= reported_pages[index]) {
      return;
    }
    completed_pages += accounted_pages - reported_pages[index];
    reported_pages[index] = accounted_pages;
    if (options.on_progress) {
      options.on_progress(completed_pages, total_pages);
    }
  };

  const auto process = [&](std::size_t index) {
    throw_if_cancelled(options.cancel);
    const auto& target = targets[index];
    auto& outcome = batch.targets[index];

    // Per-target lock: another operation (this process or another app
    // instance) writing the same output makes this target fail with a stable
    // category instead of aborting the batch.
    std::vector<std::unique_ptr<detail::output_lock>> locks;
    try {
      locks = detail::lock_output_paths(reserved_output_paths(target));
    }
    catch (const output_conflict&) {
      outcome.state = database_decrypt_state::failed;
      outcome.failure = database_decrypt_failure::output_in_use;
      outcome.error = "output path is in use by another operation";
      return;
    }

    for (const auto& candidate : candidates) {
      throw_if_cancelled(options.cancel);
      bool valid = false;
      try {
        valid = validate_key(target.encrypted_db_path, candidate.enc_key);
      }
      catch (const std::exception& error) {
        outcome.state = database_decrypt_state::failed;
        outcome.failure = database_decrypt_failure::input_invalid;
        outcome.error = error.what();
        return;
      }
      if (!valid) {
        continue;
      }

      database_decrypt_options decrypt;
      decrypt.max_workers = page_parallel_single ? options.max_workers : 1;
      decrypt.io_buffer_bytes = options.io_buffer_bytes;
      decrypt.cancel = options.cancel;
      decrypt.on_progress = [&advance_pages, index](std::size_t pages_done, std::size_t) {
        advance_pages(index, pages_done);
      };
      try {
        outcome.failure = database_decrypt_failure::none;
        outcome.wal = write_output(target.encrypted_db_path, target.output_db_path,
          candidate.enc_key, decrypt, true, &outcome.failure);
        outcome.state = database_decrypt_state::decrypted;
      }
      catch (const operation_cancelled&) {
        throw;
      }
      catch (const std::exception& error) {
        outcome.state = database_decrypt_state::failed;
        if (outcome.failure == database_decrypt_failure::none) {
          outcome.failure = database_decrypt_failure::processing_failed;
        }
        outcome.error = error.what();
      }
      return;
    }

    outcome.state = database_decrypt_state::no_valid_key;
    outcome.failure = database_decrypt_failure::no_valid_key;
  };

  try {
    parallel_for(targets.size(), target_workers, process, options.cancel);
  }
  catch (const operation_cancelled&) {
    batch.cancelled = true;
  }
  for (const auto& outcome : batch.targets) {
    if (outcome.state == database_decrypt_state::not_processed) {
      batch.cancelled = true;
    }
  }
  return batch;
}

} // namespace ksana::core
