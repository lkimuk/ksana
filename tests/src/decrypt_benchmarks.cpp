#include "temp_directory.h"

#include <ksana/core/decryptor.h>
#include <ksana/core/parallel.h>

#include "synthetic_database.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace ksana::test;
using clock_type = std::chrono::steady_clock;

constexpr double mib_per_second(double bytes, double milliseconds) {
  return bytes * 1000.0 / (milliseconds * 1024.0 * 1024.0);
}
static_assert(mib_per_second(1048576, 1000) == 1.0);

double run_single(const std::filesystem::path& source,
  const std::filesystem::path& output,
  const ksana::key_type& key,
  const ksana::core::database_decrypt_options& options) {
  const auto started = clock_type::now();
  ksana::core::decrypt_database(source, output, key, options);
  return std::chrono::duration<double, std::milli>(clock_type::now() - started).count();
}

} // namespace

int main() {
  try {
    const ksana::test::temp_directory temp;
    const auto& root = temp.path();
    const auto key = test_key(3);
    const auto salt = test_salt(5);
    constexpr std::size_t pages = 60000; // ~234 MiB
    const auto source = root / "encrypted.db";
    write_synthetic_encrypted_database(source, pages, key, salt);
    const auto output = root / "out.sqlite";
    const auto bytes = static_cast<double>(pages * page_size);

    std::cout << "workload: " << pages << " pages (" << (pages * page_size) / (1024 * 1024)
              << " MiB), configured workers=" << ksana::core::default_parallel_workers() << "\n";

    // One warm-up pass so file cache state is consistent across measurements.
    run_single(source, output, key, {.max_workers = 1});

    const double serial_small = run_single(source, output, key, {
      .max_workers = 1,
      .io_buffer_bytes = page_size,
    });
    const auto print = [&](const char* label, double ms, double baseline) {
      std::cout << label << ": " << ms << " ms  (" << mib_per_second(bytes, ms) << " MiB/s, "
                << baseline / ms << "x vs small-buffer serial)\n";
    };
    print("serial  (4 KiB I/O buffer)", serial_small, serial_small);

    const double serial_buffered = run_single(source, output, key, {
      .max_workers = 1,
      .io_buffer_bytes = 1024 * 1024,
    });
    print("serial  (1 MiB I/O buffer)", serial_buffered, serial_small);

    for (const std::size_t workers : { std::size_t { 2 }, ksana::core::default_parallel_workers() }) {
      if (workers <= 1) {
        continue;
      }
      const double parallel = run_single(source, output, key, {
        .max_workers = workers,
        .io_buffer_bytes = 1024 * 1024,
      });
      const auto label = "parallel(" + std::to_string(workers) + " workers, 1 MiB)";
      print(label.c_str(), parallel, serial_small);
    }

    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
