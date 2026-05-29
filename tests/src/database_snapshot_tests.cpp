#include <ksana/core/database_snapshot.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

void expect(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

std::filesystem::path make_temp_root() {
  const auto root = std::filesystem::temp_directory_path() /
                    ("ksana-database-snapshot-tests-" + std::to_string(std::rand()));
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root);
  return root;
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
  const auto root = make_temp_root();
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

  std::filesystem::remove_all(root);
}

} // namespace

int main() {
  try {
    creates_indexed_snapshot_targets();
    copies_database_and_sidecars();
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
