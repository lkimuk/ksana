#include "temp_directory.h"

#include <ksana/core/database_snapshot.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

void write_text(const std::filesystem::path& path, const std::string& text) {
  std::ofstream output(path, std::ios::binary);
  output << text;
}

std::string read_text(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void creates_indexed_snapshot_targets() {
  const auto root = std::filesystem::path("snapshot");
  const auto targets = ksana::core::make_database_snapshot_targets(
    {std::filesystem::path("message.db"), std::filesystem::path("contact.db")}, root);

  expect(targets.size() == 2, "expected two snapshot targets");
  expect(targets[0].snapshot_path == root / "0001_message.db", "first snapshot path mismatch");
  expect(targets[1].snapshot_path == root / "0002_contact.db", "second snapshot path mismatch");
}

void copies_database_and_sidecars() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "source.db";
  write_text(source, "db");
  write_text(ksana::core::database_sidecar_path(source, "-wal"), "wal");
  write_text(ksana::core::database_sidecar_path(source, "-shm"), "shm");

  const auto snapshot = root / "snapshot" / "0001_source.db";
  const auto artifacts =
    ksana::core::create_database_snapshots({{.source_path = source, .snapshot_path = snapshot}});

  expect(artifacts.size() == 3, "expected db, wal, and shm snapshot artifacts");
  expect(read_text(snapshot) == "db", "database snapshot content mismatch");
  expect(read_text(ksana::core::database_sidecar_path(snapshot, "-wal")) == "wal",
    "wal snapshot content mismatch");
  expect(read_text(ksana::core::database_sidecar_path(snapshot, "-shm")) == "shm",
    "shm snapshot content mismatch");
}

void copies_multiple_targets_in_order_with_workers() {
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source_dir = root / "source";
  const auto snapshot_dir = root / "snapshot";
  std::filesystem::create_directories(source_dir);

  std::vector<std::filesystem::path> sources;
  for (int index = 0; index < 6; ++index) {
    const auto source = source_dir / ("db" + std::to_string(index) + ".db");
    write_text(source, "payload-" + std::to_string(index));
    if (index % 2 == 0) {
      write_text(ksana::core::database_sidecar_path(source, "-wal"), "wal-" + std::to_string(index));
    }
    if (index % 3 == 0) {
      write_text(ksana::core::database_sidecar_path(source, "-shm"), "shm-" + std::to_string(index));
    }
    sources.push_back(source);
  }

  const auto targets = ksana::core::make_database_snapshot_targets(sources, snapshot_dir);
  const auto artifacts = ksana::core::create_database_snapshots(targets, {.max_workers = 0});

  std::size_t cursor = 0;
  for (std::size_t index = 0; index < targets.size(); ++index) {
    expect(artifacts.at(cursor).type == ksana::core::database_snapshot_artifact_type::database,
      "database artifact must come first for each target");
    expect(artifacts.at(cursor).path == targets[index].snapshot_path,
      "database artifact path mismatch");
    expect(read_text(targets[index].snapshot_path) == "payload-" + std::to_string(index),
      "snapshot content mismatch");
    ++cursor;
    if (index % 2 == 0) {
      expect(artifacts.at(cursor).type == ksana::core::database_snapshot_artifact_type::wal,
        "wal artifact order mismatch");
      expect(artifacts.at(cursor).path ==
               ksana::core::database_sidecar_path(targets[index].snapshot_path, "-wal"),
        "wal artifact path mismatch");
      ++cursor;
    }
    if (index % 3 == 0) {
      expect(artifacts.at(cursor).type == ksana::core::database_snapshot_artifact_type::shm,
        "shm artifact order mismatch");
      expect(artifacts.at(cursor).path ==
               ksana::core::database_sidecar_path(targets[index].snapshot_path, "-shm"),
        "shm artifact path mismatch");
      ++cursor;
    }
  }
  expect(cursor == artifacts.size(), "unexpected extra snapshot artifacts");
}

void refresh_keeps_groups_consistent() {
  namespace fs = std::filesystem;
  using namespace ksana::core;
  const ksana::test::temp_directory temp;
  const auto& root = temp.path();
  const auto source = root / "source.db";
  const auto output = root / "copy.db";
  const auto wal = root / "copy.db-wal";
  const auto shm = root / "copy.db-shm";
  write_text(source, "new");
  write_text(output, "old");
  write_text(wal, "old wal");
  write_text(shm, "old shm");
  const auto assert_old = [&]() {
    expect(read_text(output) == "old" && read_text(wal) == "old wal" && read_text(shm) == "old shm",
      "an incomplete refresh changed the previous snapshot");
  };
  cancellation_token token;
  token.request();
  try {
    create_database_snapshots({{source, output}}, {.cancel = &token});
    throw std::runtime_error("expected cancellation");
  }
  catch (const operation_cancelled&) {
    assert_old();
  }
  fs::create_directory(root / "source.db-wal");
  try {
    create_database_snapshots({{source, output}});
    throw std::runtime_error("expected sidecar copy failure");
  }
  catch (const fs::filesystem_error&) {
    assert_old();
  }
  fs::remove(root / "source.db-wal");
  {
    detail::staged_file incomplete(output);
    write_text(database_sidecar_path(incomplete.path(), "-wal"), "new wal");
    try {
      incomplete.publish_snapshot();
      throw std::runtime_error("missing staged main file should fail");
    }
    catch (const fs::filesystem_error&) {
      assert_old();
    }
  }
  try {
    create_database_snapshots({{source, output}, {source, wal}});
    throw std::runtime_error("a sidecar cannot be another output");
  }
  catch (const std::invalid_argument&) {
    assert_old();
  }
  const auto journal = root / "copy.db-journal";
  try {
    create_database_snapshots({{source, output}, {source, journal}});
    throw std::runtime_error("a rollback journal cannot be another output");
  }
  catch (const std::invalid_argument&) {
    assert_old();
  }
  write_text(journal, "old journal");
  // Fault injection: fail each forward publish step in turn and verify the
  // previous group is restored intact and no staging directory leaks.
  for (int fail_step = 1; fail_step <= 7; ++fail_step) {
    try {
      detail::staged_file staged(output);
      staged.set_publish_observer([fail_step](int step) { return step != fail_step; });
      write_text(staged.path(), "partial");
      write_text(database_sidecar_path(staged.path(), "-wal"), "new wal");
      write_text(database_sidecar_path(staged.path(), "-shm"), "new shm");
      staged.publish_snapshot();
      // Steps past the forward operations (saving 4 + installing 3 = 7) do
      // not exist; only steps within range should fail.
      throw std::runtime_error("fault injection step never reached: " + std::to_string(fail_step));
    }
    catch (const std::filesystem::filesystem_error&) {
      assert_old();
      for (const auto& entry : fs::directory_iterator(root)) {
        expect(!entry.is_directory(), "failed publish leaked a staging directory");
      }
    }
  }
  const auto files = create_database_snapshots({{source, output}});
  expect(files.size() == 1 && read_text(output) == "new", "snapshot not replaced");
  expect(!fs::exists(wal) && !fs::exists(shm) && !fs::exists(journal),
    "stale sidecars survived refresh");
  expect(fs::exists(source), "refresh removed the source database");
  for (const auto& entry : fs::directory_iterator(root)) {
    expect(!entry.is_directory(), "staging directory leaked");
  }
}

} // namespace

int main() {
  try {
    refresh_keeps_groups_consistent();
    creates_indexed_snapshot_targets();
    copies_database_and_sidecars();
    copies_multiple_targets_in_order_with_workers();
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
