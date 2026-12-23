#include "temp_directory.h"

#include <ksana/core/decryptor.h>
#include <ksana/core/key_cache.h>
#include <ksana/core/key_validator.h>

#include "synthetic_database.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace ksana::test;

std::vector<std::byte> read_all(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  std::vector<std::byte> bytes;
  char buffer[65536];
  while (input) {
    input.read(buffer, static_cast<std::streamsize>(sizeof buffer));
    const auto count = input.gcount();
    for (std::streamsize index = 0; index < count; ++index) {
      bytes.push_back(static_cast<std::byte>(static_cast<unsigned char>(buffer[index])));
    }
  }
  return bytes;
}

void write_text_file(const std::filesystem::path& path, const std::string& text) {
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  output << text;
  expect(output.good(), "failed to write test file");
  output.close();
  expect(output.good(), "failed to close test file");
}

std::string read_text_file(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

std::vector<std::byte> expected_plaintext(std::size_t pages) {
  std::vector<std::byte> expected(pages * page_size, std::byte { 0 });
  for (std::size_t index = 0; index < pages; ++index) {
    const auto page_number = static_cast<std::uint32_t>(index + 1);
    auto plaintext = fill_pattern(payload_size, page_number, 9);
    if (page_number == 1) {
      const char header[] = "SQLite format 3";
      for (std::size_t i = 0; i < 15; ++i) {
        expected[i] = static_cast<std::byte>(header[i]);
      }
      expected[15] = std::byte { 0 };
      for (std::size_t i = salt_size; i < payload_size; ++i) {
        expected[index * page_size + i] = plaintext[i];
      }
    }
    else {
      for (std::size_t i = 0; i < payload_size; ++i) {
        expected[index * page_size + i] = plaintext[i];
      }
    }
  }
  return expected;
}

void parallel_page_decrypt_matches_sequential() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "encrypted.db";
  constexpr std::size_t pages = 1200;
  const auto key = test_key(3);
  const auto salt = test_salt(5);
  write_synthetic_encrypted_database(source, pages, key, salt);

  const auto sequential = root / "sequential.sqlite";
  const auto parallel = root / "parallel.sqlite";
  ksana::core::decrypt_database(source, sequential, key, {.max_workers = 1});
  ksana::core::decrypt_database(source, parallel, key, {.max_workers = 0});

  const auto expected = expected_plaintext(pages);
  expect(read_all(sequential) == expected, "sequential decryption output mismatch");
  expect(read_all(parallel) == expected, "parallel decryption output mismatch");
  expect(ksana::core::validate_key(source, key), "synthetic database key must validate");
  expect(!ksana::core::validate_key(source, test_key(99)), "wrong key must not validate");
}

void cache_validation_keeps_database_order() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  constexpr std::size_t databases = 10;
  std::vector<std::filesystem::path> paths;
  std::vector<ksana::core::key_cache_entry> entries;
  for (std::size_t index = 0; index < databases; ++index) {
    const auto path = root / ("db" + std::to_string(index) + ".db");
    const auto key = test_key(static_cast<std::uint8_t>(index + 1));
    const auto salt = test_salt(static_cast<std::uint8_t>(index + 1));
    write_synthetic_encrypted_database(path, 1, key, salt);
    paths.push_back(path);
    entries.push_back({.salt = salt, .key = key});
  }
  // Entries arrive in reverse database order, each with a decoy entry that
  // shares the salt but has the wrong key in front of the real one.
  std::vector<ksana::core::key_cache_entry> ordered;
  for (std::size_t reverse = databases; reverse > 0; --reverse) {
    const auto& entry = entries[reverse - 1];
    ordered.push_back({.salt = entry.salt, .key = test_key(200)});
    ordered.push_back(entry);
  }

  const auto result = ksana::core::validate_cached_keys(paths, ordered);
  expect(result.candidates.size() == databases, "expected one validated key per database");
  for (std::size_t index = 0; index < databases; ++index) {
    expect(result.candidates[index].enc_key == entries[index].key,
      "validated candidates must follow database order");
    expect(result.candidates[index].salt == entries[index].salt, "candidate salt mismatch");
    expect(result.covered_paths.count(paths[index]) == 1, "covered path missing");
  }
}

void buffered_io_size_does_not_change_output() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "encrypted.db";
  constexpr std::size_t pages = 1100;
  const auto key = test_key(4);
  write_synthetic_encrypted_database(source, pages, key, test_salt(7));

  const auto expected = expected_plaintext(pages);
  for (const std::size_t buffer_bytes : { 4096u, 24576u, 1024u * 1024u }) {
    const auto output = root / ("out_" + std::to_string(buffer_bytes) + ".sqlite");
    ksana::core::database_decrypt_options options;
    options.max_workers = 0;
    options.io_buffer_bytes = buffer_bytes;
    ksana::core::decrypt_database(source, output, key, options);
    expect(read_all(output) == expected,
      "buffered/parallel decryption output must match for every buffer size");
  }
}

void progress_is_monotonic_and_final() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "encrypted.db";
  constexpr std::size_t pages = 1300;
  const auto key = test_key(11);
  write_synthetic_encrypted_database(source, pages, key, test_salt(13));

  std::mutex mutex;
  std::vector<std::pair<std::size_t, std::size_t>> reports;
  ksana::core::database_decrypt_options options;
  options.max_workers = 0;
  options.io_buffer_bytes = 32768;
  options.on_progress = [&](std::size_t done, std::size_t total) {
    std::lock_guard lock(mutex);
    reports.emplace_back(done, total);
  };
  ksana::core::decrypt_database(source, root / "out.sqlite", key, options);
  expect(!reports.empty(), "progress must be reported during decryption");
  std::size_t previous = 0;
  for (const auto& [done, total] : reports) {
    expect(total == pages, "progress total must equal the database page count");
    expect(done >= previous, "progress must be monotonically non-decreasing");
    expect(done <= total, "progress must never exceed the total");
    previous = done;
  }
  expect(reports.back().first == pages, "final progress must reach the total");
}

void cancelling_decryption_removes_partial_output() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "encrypted.db";
  constexpr std::size_t pages = 6000;
  const auto key = test_key(21);
  write_synthetic_encrypted_database(source, pages, key, test_salt(23));
  const auto output = root / "out.sqlite";

  ksana::core::cancellation_token cancel;
  bool cancelled = false;
  try {
    ksana::core::database_decrypt_options options;
    options.max_workers = 0;
    options.io_buffer_bytes = 16384;
    options.cancel = &cancel;
    options.on_progress = [&](std::size_t done, std::size_t) {
      if (done >= 256) {
        cancel.request();
      }
    };
    ksana::core::decrypt_database(source, output, key, options);
  }
  catch (const ksana::core::operation_cancelled&) {
    cancelled = true;
  }
  expect(cancelled, "decryption must throw operation_cancelled");
  expect(!std::filesystem::exists(output), "partial output must be removed after cancellation");
  std::ofstream(output, std::ios::binary) << "old";
  const auto previous = read_all(output);
  ksana::core::cancellation_token retry;
  ksana::core::database_decrypt_options options;
  options.cancel = &retry;
  options.on_progress = [&](std::size_t done, std::size_t total) {
    if (done == total) retry.request();
  };
  try {
    ksana::core::decrypt_database_with_wal(source, output, key, options);
    throw std::runtime_error("last-buffer stop must prevent publication");
  }
  catch (const ksana::core::operation_cancelled&) {
    expect(read_all(output) == previous, "late cancellation destroyed old output");
  }
  std::ofstream(root / "encrypted.db-wal", std::ios::binary) << "truncated";
  bool failed = false;
  try {
    ksana::core::decrypt_database_with_wal(source, output, key);
  }
  catch (const std::runtime_error&) {
    failed = true;
  }
  expect(failed && read_all(output) == previous, "post-write failure destroyed old output");
  // Stale WAL/SHM/journal next to a previous output must not block a new
  // publish, be replayed against the new file, or survive it.
  std::ofstream(root / "out.sqlite-wal", std::ios::binary) << "old wal";
  std::ofstream(root / "out.sqlite-shm", std::ios::binary) << "old shm";
  std::ofstream(root / "out.sqlite-journal", std::ios::binary) << "old journal";
  ksana::core::decrypt_database(source, output, key);
  expect(read_all(output) == expected_plaintext(pages), "publish over stale sidecars failed");
  expect(!std::filesystem::exists(root / "out.sqlite-wal") &&
         !std::filesystem::exists(root / "out.sqlite-shm") &&
         !std::filesystem::exists(root / "out.sqlite-journal"),
    "stale SQLite sidecars survived publish");
  // Fault injection on the decrypt publish path: fail each forward rename in
  // turn; the previous group (main + sidecars) must be restored unchanged.
  for (int fail_step = 1; fail_step <= 5; ++fail_step) {
    write_text_file(output, "previous main");
    write_text_file(root / "out.sqlite-wal", "previous wal");
    write_text_file(root / "out.sqlite-shm", "previous shm");
    write_text_file(root / "out.sqlite-journal", "previous journal");
    try {
      ksana::core::detail::staged_file staged(output);
      staged.set_publish_observer([fail_step](int step) { return step != fail_step; });
      write_text_file(staged.path(), "new main");
      staged.publish();
      throw std::runtime_error("decrypt fault injection step never reached");
    }
    catch (const std::filesystem::filesystem_error&) {
      expect(read_text_file(output) == "previous main" &&
             read_text_file(root / "out.sqlite-wal") == "previous wal" &&
             read_text_file(root / "out.sqlite-shm") == "previous shm" &&
             read_text_file(root / "out.sqlite-journal") == "previous journal",
        "decrypt publish rollback did not restore the previous group");
    }
    for (const auto& entry : std::filesystem::directory_iterator(root)) {
      expect(!entry.is_directory(), "failed decrypt publish leaked a staging directory");
    }
  }
  // Existing output without sidecars also publishes cleanly.
  write_text_file(output, "previous main");
  ksana::core::decrypt_database(source, output, key);
  expect(read_all(output) == expected_plaintext(pages), "publish over plain output failed");
  for (const auto& entry : std::filesystem::directory_iterator(root)) {
    expect(!entry.is_directory(), "cancel or failure left a staging directory");
  }
}

void reject_path_collisions_before_writing() {
  const temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "input.db";
  const auto output = root / "out.db";
  std::ofstream(source) << "source";
  std::ofstream(output) << "previous";
  const auto before = read_all(output);
  const auto check = [&](const auto& other) {
    try {
      ksana::core::decrypt_database_batch({{source, output}, {source, other}}, {});
      throw std::runtime_error("expected conflicting output rejection");
    }
    catch (const std::invalid_argument&) {
      expect(read_all(output) == before, "conflict modified an earlier output");
    }
  };
  check(root / "." / "out.db");
  check(source);
  check(root / "out.db-wal");
  check(root / "input.db-shm");
#ifdef _WIN32
  check(root / "OUT.db");
#endif
}


void batch_handles_valid_invalid_duplicate_and_corrupt_targets() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto key = test_key(31);
  std::vector<ksana::core::database_decrypt_target> targets;
  std::vector<ksana::key_candidate> candidates;

  // Two valid targets sharing one key, one target for an unknown key, one
  // garbage file.
  for (int index = 0; index < 2; ++index) {
    const auto encrypted = root / ("valid" + std::to_string(index) + ".db");
    write_synthetic_encrypted_database(encrypted, 40, key, test_salt(32));
    targets.push_back({.encrypted_db_path = encrypted, .output_db_path = root / ("valid" + std::to_string(index) + ".sqlite")});
  }
  const auto unknown = root / "unknown.db";
  write_synthetic_encrypted_database(unknown, 12, test_key(77), test_salt(78));
  targets.push_back({.encrypted_db_path = unknown, .output_db_path = root / "unknown.sqlite"});
  const auto garbage = root / "garbage.db";
  {
    std::ofstream out(garbage, std::ios::binary);
    out << "not a database";
  }
  targets.push_back({.encrypted_db_path = garbage, .output_db_path = root / "garbage.sqlite"});

  ksana::key_candidate wrong {};
  wrong.enc_key = test_key(99);
  ksana::key_candidate right {};
  right.enc_key = key;
  candidates = {wrong, right, right};

  std::size_t written = 0, planned = 0;
  ksana::core::database_decrypt_batch_options options;
  options.max_workers = 0;
  options.on_progress = [&](std::size_t done, std::size_t total) {
    written = done;
    planned = total;
  };
  const auto batch = ksana::core::decrypt_database_batch(targets, candidates, options);

  expect(!batch.cancelled, "completed batch must not be marked cancelled");
  expect(batch.targets.size() == 4, "batch result must align with targets");
  expect(batch.targets[0].state == ksana::core::database_decrypt_state::decrypted, "target 0 must decrypt");
  expect(batch.targets[1].state == ksana::core::database_decrypt_state::decrypted, "target 1 must decrypt");
  expect(batch.targets[2].state == ksana::core::database_decrypt_state::no_valid_key, "unknown key must be reported");
  expect(batch.targets[3].state == ksana::core::database_decrypt_state::failed, "garbage file must fail");
  expect(std::filesystem::exists(root / "valid0.sqlite") && std::filesystem::exists(root / "valid1.sqlite"),
    "decrypted outputs must exist");
  expect(!std::filesystem::exists(root / "unknown.sqlite"), "unverified target must not produce output");
  expect(written == 80 && planned == 92, "skipped files must not inflate written page count");
  expect(batch.targets[2].failure == ksana::core::database_decrypt_failure::no_valid_key,
    "unknown key must carry the no_valid_key category");
  expect(batch.targets[3].failure == ksana::core::database_decrypt_failure::input_invalid,
    "garbage input must carry the input_invalid category");
  expect(batch.targets[0].failure == ksana::core::database_decrypt_failure::none,
    "decrypted target must not carry a failure category");
}

void batch_reports_output_conflict_without_aborting_other_targets() {
  const temp_directory temp;
  const auto& root = temp.path();
  const auto key = test_key(61);
  auto source_a = root / "a.db";
  auto source_b = root / "b.db";
  write_synthetic_encrypted_database(source_a, 30, key, test_salt(62));
  write_synthetic_encrypted_database(source_b, 30, key, test_salt(63));
  auto output_a = root / "a.sqlite";
  auto output_b = root / "b.sqlite";
  write_text_file(output_a, "old a");
  write_text_file(output_b, "old b");

  ksana::key_candidate candidate {};
  candidate.enc_key = key;

  // Simulate another operation holding the output lock for target A.
  {
    ksana::core::detail::output_lock held(output_a);
    ksana::core::database_decrypt_batch_options options;
    options.max_workers = 1;
    const auto batch = ksana::core::decrypt_database_batch(
      {{source_a, output_a}, {source_b, output_b}}, { candidate }, options);
    expect(batch.targets[0].state == ksana::core::database_decrypt_state::failed &&
           batch.targets[0].failure == ksana::core::database_decrypt_failure::output_in_use,
      "held output must fail with output_in_use");
    expect(read_text_file(output_a) == "old a", "conflict must leave existing output unchanged");
    expect(batch.targets[1].state == ksana::core::database_decrypt_state::decrypted,
      "other targets must still be processed");
    expect(read_all(output_b) == expected_plaintext(30), "unrelated target output mismatch");
    expect(!batch.cancelled, "output conflict must not mark the batch cancelled");
  }

  // The single-target API throws output_conflict instead of reporting an outcome.
  bool threw = false;
  {
    ksana::core::detail::output_lock held(output_a);
    try {
      ksana::core::decrypt_database(source_a, output_a, key);
    }
    catch (const ksana::core::output_conflict&) {
      threw = true;
    }
  }
  expect(threw, "single-target decrypt must throw output_conflict");
  expect(read_text_file(output_a) == "old a", "single-target conflict must preserve output");

  // Once released, the same target decrypts normally.
  const auto after = ksana::core::decrypt_database_batch(
    {{source_a, output_a}, {source_b, output_b}}, { candidate });
  expect(after.targets[0].state == ksana::core::database_decrypt_state::decrypted,
    "released output must be writable again");
  expect(read_all(output_a) == expected_plaintext(30), "retry output mismatch");

  // Locks are case-insensitive path aliases on Windows.
  {
    ksana::core::detail::output_lock held(output_a);
    bool conflict = false;
    try {
      ksana::core::detail::output_lock second(root / "A.SQLITE");
    }
    catch (const ksana::core::output_conflict&) {
      conflict = true;
    }
    expect(conflict, "another operation on the same path must conflict");
  }
  // A lock released on destruction allows acquisition again.
  expect(([&root] {
    try {
      ksana::core::detail::output_lock lock(root / "a.sqlite");
      return true;
    }
    catch (...) {
      return false;
    }
  })(), "released lock must be acquirable");
}

void batch_cancellation_reports_partial_results() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto key = test_key(41);
  std::vector<ksana::core::database_decrypt_target> targets;
  for (int index = 0; index < 6; ++index) {
    const auto encrypted = root / ("db" + std::to_string(index) + ".db");
    write_synthetic_encrypted_database(encrypted, 20, key, test_salt(42));
    targets.push_back({.encrypted_db_path = encrypted, .output_db_path = root / ("db" + std::to_string(index) + ".sqlite")});
  }
  ksana::key_candidate candidate {};
  candidate.enc_key = key;

  ksana::core::cancellation_token cancel;
  ksana::core::database_decrypt_batch_options options;
  options.max_workers = 1;
  options.cancel = &cancel;
  // Cancel after the first target starts decrypting so later work is skipped.
  std::atomic<std::size_t> progress_events { 0 };
  options.on_progress = [&](std::size_t, std::size_t) {
    if (progress_events.fetch_add(1) == 0) {
      cancel.request();
    }
  };
  const auto batch = ksana::core::decrypt_database_batch(targets, { candidate }, options);
  expect(batch.cancelled, "cancelled batch must be flagged");
  std::size_t processed = 0;
  for (std::size_t index = 0; index < batch.targets.size(); ++index) {
    if (batch.targets[index].state == ksana::core::database_decrypt_state::not_processed) {
      expect(!std::filesystem::exists(root / ("db" + std::to_string(index) + ".sqlite")),
        "unprocessed targets must not leave output files");
    }
    else {
      ++processed;
    }
  }
  expect(processed < targets.size(), "cancellation must leave some targets unprocessed");
}

void batch_twenty_targets_under_parallel_load() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto key = test_key(51);
  constexpr std::size_t count = 20;
  std::vector<ksana::core::database_decrypt_target> targets;
  std::vector<std::vector<std::byte>> expected;
  for (std::size_t index = 0; index < count; ++index) {
    const auto encrypted = root / ("db" + std::to_string(index) + ".db");
    const std::size_t pages = 9 + index % 7;
    write_synthetic_encrypted_database(encrypted, pages, key, test_salt(52));
    targets.push_back({.encrypted_db_path = encrypted, .output_db_path = root / ("db" + std::to_string(index) + ".sqlite")});
    expected.push_back(expected_plaintext(pages));
  }
  ksana::key_candidate wrong {};
  wrong.enc_key = test_key(98);
  ksana::key_candidate right {};
  right.enc_key = key;
  ksana::core::database_decrypt_batch_options options;
  options.max_workers = 0;
  const auto batch = ksana::core::decrypt_database_batch(targets, { wrong, right }, options);
  for (std::size_t index = 0; index < count; ++index) {
    expect(batch.targets[index].state == ksana::core::database_decrypt_state::decrypted,
      "every target must decrypt");
    expect(read_all(targets[index].output_db_path) == expected[index],
      "parallel batch output must match the sequential plaintext");
  }
}

} // namespace

int main() {
  try {
    parallel_page_decrypt_matches_sequential();
    cache_validation_keeps_database_order();
    buffered_io_size_does_not_change_output();
    progress_is_monotonic_and_final();
    reject_path_collisions_before_writing();
    cancelling_decryption_removes_partial_output();
    batch_handles_valid_invalid_duplicate_and_corrupt_targets();
    batch_reports_output_conflict_without_aborting_other_targets();
    batch_cancellation_reports_partial_results();
    batch_twenty_targets_under_parallel_load();
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
