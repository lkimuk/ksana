#ifdef _WIN32

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>

#include <ksana/core/database_discovery.h>
#include <ksana/core/key.hpp>

#include "../../src/core/database.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct handle_guard {
  HANDLE handle = nullptr;
  explicit handle_guard(HANDLE value = nullptr) : handle(value) {}
  ~handle_guard() {
    if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
      CloseHandle(handle);
    }
  }
  handle_guard(const handle_guard&) = delete;
  handle_guard& operator=(const handle_guard&) = delete;
  [[nodiscard]] HANDLE get() const noexcept { return handle; }
};

struct process_info {
  std::uint32_t pid = 0;
  std::string name;
  std::uint64_t working_set = 0;
};

struct memory_region {
  std::uint64_t base = 0;
  std::size_t size = 0;
};

struct target_db {
  std::filesystem::path path;
  ksana::core::page_bytes page {};
  ksana::salt_type salt {};
};

struct scan_options {
  std::optional<std::uint32_t> pid;
  std::size_t window_bytes = 32 * 1024;
  std::size_t stride = 8;
  std::size_t max_region_size = 256ull * 1024ull * 1024ull;
  std::size_t max_candidates = 250000;
  std::string target_filter;
  bool target_exact = false;
  bool stop_after_first_window = false;
  bool scan_contexts = false;
};

struct scan_window {
  std::uint64_t region_base = 0;
  std::size_t begin = 0;
  std::size_t end = 0;
  std::vector<std::size_t> target_indices;
};

constexpr std::array<std::byte, 32> mask {
  std::byte { 0x55 },
  std::byte { 0xe8 },
  std::byte { 0x9c },
  std::byte { 0x9f },
  std::byte { 0xcc },
  std::byte { 0x23 },
  std::byte { 0xe3 },
  std::byte { 0x28 },
  std::byte { 0x3f },
  std::byte { 0x46 },
  std::byte { 0x54 },
  std::byte { 0xd4 },
  std::byte { 0xf9 },
  std::byte { 0xd7 },
  std::byte { 0x23 },
  std::byte { 0x7e },
  std::byte { 0x4a },
  std::byte { 0xcc },
  std::byte { 0x82 },
  std::byte { 0xe5 },
  std::byte { 0xca },
  std::byte { 0xd1 },
  std::byte { 0x41 },
  std::byte { 0x2c },
  std::byte { 0x5f },
  std::byte { 0xc6 },
  std::byte { 0x59 },
  std::byte { 0xcb },
  std::byte { 0x2a },
  std::byte { 0x33 },
  std::byte { 0xad },
  std::byte { 0xaf },
};

std::string narrow_ascii(const wchar_t* value) {
  std::string result;
  while (*value != L'\0') {
    result.push_back(static_cast<char>(*value));
    ++value;
  }
  return result;
}

std::string lower_ascii(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return value;
}

std::string hex64(std::uint64_t value) {
  std::ostringstream out;
  out << "0x" << std::hex << std::nouppercase << value;
  return out.str();
}

std::optional<std::uint32_t> parse_pid(std::string_view value) {
  std::uint32_t result = 0;
  for (char ch : value) {
    if (ch < '0' || ch > '9') {
      return std::nullopt;
    }
    result = result * 10 + static_cast<std::uint32_t>(ch - '0');
  }
  return result;
}

scan_options parse_options(int argc, char** argv) {
  scan_options options;
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--pid" && i + 1 < argc) {
      options.pid = parse_pid(argv[++i]);
    } else if (arg == "--window-kb" && i + 1 < argc) {
      options.window_bytes = static_cast<std::size_t>(std::stoull(argv[++i])) * 1024;
    } else if (arg == "--stride" && i + 1 < argc) {
      options.stride = static_cast<std::size_t>(std::stoull(argv[++i]));
    } else if (arg == "--max-candidates" && i + 1 < argc) {
      options.max_candidates = static_cast<std::size_t>(std::stoull(argv[++i]));
    } else if (arg == "--target" && i + 1 < argc) {
      options.target_filter = argv[++i];
    } else if (arg == "--target-exact" && i + 1 < argc) {
      options.target_filter = argv[++i];
      options.target_exact = true;
    } else if (arg == "--stop-after-first-window") {
      options.stop_after_first_window = true;
    } else if (arg == "--scan-contexts") {
      options.scan_contexts = true;
    } else {
      throw std::runtime_error(
        "usage: find_weixin_masked_keys [--pid PID] [--window-kb N] [--stride N] "
        "[--max-candidates N] [--target NAME] [--target-exact NAME] "
        "[--stop-after-first-window] [--scan-contexts]");
    }
  }
  if (options.stride == 0) {
    throw std::runtime_error("stride must be positive");
  }
  return options;
}

std::vector<process_info> find_weixin_processes() {
  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("CreateToolhelp32Snapshot(process) failed");
  }

  std::vector<process_info> result;
  PROCESSENTRY32W entry {};
  entry.dwSize = sizeof(entry);

  for (BOOL ok = Process32FirstW(snapshot.get(), &entry); ok;
       ok = Process32NextW(snapshot.get(), &entry)) {
    const auto name = narrow_ascii(entry.szExeFile);
    if (lower_ascii(name) == "weixin.exe") {
      result.push_back(process_info { entry.th32ProcessID, name, 0 });
    }
  }

  std::sort(result.begin(), result.end(), [](const auto& lhs, const auto& rhs) {
    return lhs.pid < rhs.pid;
  });
  return result;
}

bool process_has_module(std::uint32_t pid, std::string_view wanted_name) {
  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    return false;
  }

  MODULEENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  const auto wanted = lower_ascii(std::string(wanted_name));
  for (BOOL ok = Module32FirstW(snapshot.get(), &entry); ok;
       ok = Module32NextW(snapshot.get(), &entry)) {
    if (lower_ascii(narrow_ascii(entry.szModule)) == wanted) {
      return true;
    }
  }
  return false;
}

std::uint32_t choose_pid(const scan_options& options) {
  if (options.pid) {
    return *options.pid;
  }

  for (const auto& process : find_weixin_processes()) {
    if (process_has_module(process.pid, "Weixin.dll")) {
      return process.pid;
    }
  }
  throw std::runtime_error("no Weixin.exe process with Weixin.dll found");
}

bool is_readable_protection(DWORD protect) {
  if ((protect & PAGE_GUARD) != 0 || (protect & PAGE_NOACCESS) != 0) {
    return false;
  }
  const DWORD base = protect & 0xff;
  return base == PAGE_READONLY || base == PAGE_READWRITE || base == PAGE_WRITECOPY ||
         base == PAGE_EXECUTE_READ || base == PAGE_EXECUTE_READWRITE ||
         base == PAGE_EXECUTE_WRITECOPY;
}

std::vector<memory_region> list_regions(HANDLE process, std::size_t max_region_size) {
  std::vector<memory_region> regions;
  std::uint64_t address = 0;
  MEMORY_BASIC_INFORMATION mbi {};
  while (VirtualQueryEx(process, reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) ==
         sizeof(mbi)) {
    if (mbi.State == MEM_COMMIT && is_readable_protection(mbi.Protect) && mbi.RegionSize > 0 &&
        mbi.RegionSize <= max_region_size) {
      regions.push_back(memory_region {
        reinterpret_cast<std::uint64_t>(mbi.BaseAddress),
        mbi.RegionSize,
      });
    }

    const auto next = reinterpret_cast<std::uint64_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (next <= address) {
      break;
    }
    address = next;
  }
  return regions;
}

std::vector<std::byte> read_memory(HANDLE process, const memory_region& region) {
  std::vector<std::byte> buffer(region.size);
  SIZE_T bytes_read = 0;
  if (!ReadProcessMemory(process,
        reinterpret_cast<LPCVOID>(region.base),
        buffer.data(),
        buffer.size(),
        &bytes_read)) {
    return {};
  }
  buffer.resize(static_cast<std::size_t>(bytes_read));
  return buffer;
}

bool target_matches(const std::filesystem::path& path,
  std::string_view target_filter,
  bool target_exact) {
  if (target_filter.empty()) {
    return true;
  }

  const auto filename = path.filename().string();
  if (target_exact) {
    return filename == target_filter;
  }
  return filename.find(std::string(target_filter)) != std::string::npos;
}

std::vector<std::byte> read_memory(HANDLE process, std::uint64_t address, std::size_t size) {
  std::vector<std::byte> buffer(size);
  SIZE_T bytes_read = 0;
  if (!ReadProcessMemory(process,
        reinterpret_cast<LPCVOID>(address),
        buffer.data(),
        buffer.size(),
        &bytes_read)) {
    return {};
  }
  buffer.resize(static_cast<std::size_t>(bytes_read));
  return buffer;
}

std::uint32_t read_u32_le(const std::vector<std::byte>& data, std::size_t offset) {
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < sizeof(value); ++i) {
    value |= static_cast<std::uint32_t>(std::to_integer<unsigned char>(data[offset + i])) << (i * 8);
  }
  return value;
}

std::uint64_t read_u64_le(const std::vector<std::byte>& data, std::size_t offset) {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < sizeof(value); ++i) {
    value |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(data[offset + i])) << (i * 8);
  }
  return value;
}

bool plausible_user_pointer(std::uint64_t value) {
  return value >= 0x10000ull && value < 0x0000800000000000ull;
}

std::vector<target_db> load_targets(std::string_view target_filter, bool target_exact) {
  std::vector<target_db> targets;
  const auto groups = ksana::core::discover_databases();
  for (const auto& path : ksana::core::flatten_databases(groups)) {
    if (!target_matches(path, target_filter, target_exact)) {
      continue;
    }
    try {
      target_db target;
      target.path = path;
      target.page = ksana::core::read_page(path, 1);
      target.salt = ksana::core::extract_salt(target.page);
      targets.push_back(std::move(target));
    } catch (const std::exception&) {
    }
  }
  return targets;
}

std::vector<std::size_t> find_salt_hits(
  const std::vector<std::byte>& data, const ksana::salt_type& salt) {
  std::vector<std::size_t> hits;
  const auto& bytes = salt.bytes();
  for (std::size_t i = 0; i + bytes.size() <= data.size(); ++i) {
    if (std::equal(bytes.begin(), bytes.end(), data.begin() + static_cast<std::ptrdiff_t>(i))) {
      hits.push_back(i);
    }
  }
  return hits;
}

ksana::key_type decode_masked_key(const std::vector<std::byte>& data, std::size_t offset) {
  ksana::key_type key;
  for (std::size_t i = 0; i < key.size(); ++i) {
    key.bytes()[i] = data[offset + i] ^ mask[i];
  }
  return key;
}

ksana::key_type decode_masked_key_bytes(const std::vector<std::byte>& data) {
  ksana::key_type key;
  for (std::size_t i = 0; i < key.size(); ++i) {
    key.bytes()[i] = data[i] ^ mask[i];
  }
  return key;
}

std::optional<ksana::key_type> raw_key_bytes(const std::vector<std::byte>& data) {
  if (data.size() < ksana::key_type::byte_size) {
    return std::nullopt;
  }

  ksana::key_type key;
  std::copy_n(data.begin(), key.size(), key.bytes().begin());
  return key;
}

bool validate_target(const target_db& target, const ksana::key_type& key) {
  try {
    return ksana::core::verify_page_hmac(target.page, key, 1);
  } catch (const std::exception&) {
    return false;
  }
}

bool report_if_valid(const std::vector<target_db>& targets,
  const ksana::key_type& key,
  std::string_view source,
  std::uint64_t context_address,
  std::uint64_t holder_address,
  std::uint64_t key_address,
  std::set<std::string>& reported_keys) {
  const auto key_hex = key.to_hex();
  if (reported_keys.find(key_hex) != reported_keys.end()) {
    return false;
  }

  bool found = false;
  for (const auto& target : targets) {
    if (!validate_target(target, key)) {
      continue;
    }

    if (!found) {
      reported_keys.insert(key_hex);
      std::cout << "FOUND " << source << " context=" << hex64(context_address)
                << " holder=" << hex64(holder_address) << " key_ptr=" << hex64(key_address)
                << " decoded_key=" << key_hex << '\n';
      found = true;
    }
    std::cout << "  matches " << target.path.filename().string() << '\n';
  }
  if (found) {
    std::cout.flush();
  }
  return found;
}

std::string target_names(const std::vector<target_db>& targets, const std::vector<std::size_t>& indices) {
  std::string result;
  for (const auto index : indices) {
    if (!result.empty()) {
      result += ", ";
    }
    result += targets[index].path.filename().string();
  }
  return result;
}

std::size_t scan_codec_contexts(HANDLE process,
  const std::vector<memory_region>& regions,
  const std::vector<target_db>& targets,
  std::set<std::string>& reported_keys,
  std::size_t max_candidates) {
  std::size_t candidates = 0;
  std::size_t plausible_contexts = 0;

  for (const auto& region : regions) {
    const auto data = read_memory(process, region);
    if (data.size() < 128) {
      continue;
    }

    for (std::size_t offset = 0; offset + 128 <= data.size(); offset += 8) {
      const auto key_size = read_u32_le(data, offset + 16);
      if (key_size != 32) {
        continue;
      }

      const auto context_address = region.base + offset;
      for (const auto holder_offset : { 104ull, 112ull }) {
        const auto holder_address = read_u64_le(data, offset + static_cast<std::size_t>(holder_offset));
        if (!plausible_user_pointer(holder_address)) {
          continue;
        }

        const auto holder = read_memory(process, holder_address, 32);
        if (holder.size() < 24) {
          continue;
        }

        ++plausible_contexts;
        for (const auto key_pointer_offset : { 8ull, 16ull }) {
          const auto key_address = read_u64_le(holder, static_cast<std::size_t>(key_pointer_offset));
          if (!plausible_user_pointer(key_address)) {
            continue;
          }

          const auto key_bytes = read_memory(process, key_address, ksana::key_type::byte_size);
          if (key_bytes.size() != ksana::key_type::byte_size) {
            continue;
          }

          ++candidates;
          if (const auto raw = raw_key_bytes(key_bytes)) {
            report_if_valid(targets,
              *raw,
              "codec-context/raw",
              context_address,
              holder_address,
              key_address,
              reported_keys);
          }

          report_if_valid(targets,
            decode_masked_key_bytes(key_bytes),
            "codec-context/masked",
            context_address,
            holder_address,
            key_address,
            reported_keys);

          if (candidates >= max_candidates) {
            std::cout << "context candidate limit reached\n";
            std::cout << "context_plausible=" << plausible_contexts
                      << " context_candidates=" << candidates << '\n';
            return candidates;
          }
        }
      }
    }
  }

  std::cout << "context_plausible=" << plausible_contexts
            << " context_candidates=" << candidates << '\n';
  return candidates;
}

std::vector<scan_window> build_windows_for_region(const std::vector<std::byte>& data,
  std::uint64_t region_base,
  const std::vector<target_db>& targets,
  std::size_t window_bytes) {
  std::vector<scan_window> windows;

  for (std::size_t target_index = 0; target_index < targets.size(); ++target_index) {
    for (const auto hit : find_salt_hits(data, targets[target_index].salt)) {
      const auto begin = hit > window_bytes ? hit - window_bytes : 0;
      const auto end = std::min(data.size(), hit + targets[target_index].salt.size() + window_bytes);
      windows.push_back(scan_window { region_base, begin, end, { target_index } });
    }
  }

  std::sort(windows.begin(), windows.end(), [](const auto& lhs, const auto& rhs) {
    if (lhs.begin != rhs.begin) {
      return lhs.begin < rhs.begin;
    }
    return lhs.end < rhs.end;
  });

  std::vector<scan_window> merged;
  for (auto& window : windows) {
    if (merged.empty() || window.begin > merged.back().end) {
      merged.push_back(std::move(window));
      continue;
    }
    merged.back().end = std::max(merged.back().end, window.end);
    merged.back().target_indices.insert(merged.back().target_indices.end(),
      window.target_indices.begin(),
      window.target_indices.end());
    std::sort(merged.back().target_indices.begin(), merged.back().target_indices.end());
    merged.back().target_indices.erase(std::unique(merged.back().target_indices.begin(),
                                         merged.back().target_indices.end()),
      merged.back().target_indices.end());
  }

  return merged;
}

} // namespace

int main(int argc, char** argv) try {
  const auto options = parse_options(argc, argv);
  const auto pid = choose_pid(options);
  handle_guard process(OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid));
  if (process.get() == nullptr) {
    throw std::runtime_error("OpenProcess failed");
  }

  const auto targets = load_targets(options.target_filter, options.target_exact);
  if (targets.empty()) {
    throw std::runtime_error("no local encrypted db targets discovered");
  }

  std::cout << "pid=" << pid << '\n';
  std::cout << "targets=" << targets.size() << '\n';
  for (const auto& target : targets) {
    std::cout << "  " << target.path.filename().string() << " salt=" << target.salt.to_hex()
              << '\n';
  }
  std::cout << "mask=";
  for (const auto byte : mask) {
    std::cout << std::setw(2) << std::setfill('0') << std::hex
              << std::to_integer<unsigned int>(byte);
  }
  std::cout << std::dec << std::setfill(' ') << '\n';

  const auto regions = list_regions(process.get(), options.max_region_size);
  std::cout << "regions=" << regions.size() << " window=" << options.window_bytes
            << " stride=" << options.stride << " max_candidates=" << options.max_candidates
            << '\n';
  std::cout.flush();

  std::set<std::string> reported_keys;
  if (options.scan_contexts) {
    scan_codec_contexts(process.get(), regions, targets, reported_keys, options.max_candidates);
    std::cout << "found=" << reported_keys.size() << '\n';
    return reported_keys.empty() ? 2 : 0;
  }

  std::size_t salt_hit_count = 0;
  std::size_t candidates = 0;

  for (const auto& region : regions) {
    const auto data = read_memory(process.get(), region);
    if (data.size() < ksana::key_type::byte_size) {
      continue;
    }

    const auto windows =
      build_windows_for_region(data, region.base, targets, options.window_bytes);
    if (windows.empty()) {
      continue;
    }
    salt_hit_count += windows.size();
    std::cout << "region " << hex64(region.base) << " size=" << data.size()
              << " windows=" << windows.size() << '\n';

    for (const auto& window : windows) {
      const auto found_before_window = reported_keys.size();
      std::cout << "  window " << hex64(region.base + window.begin) << ".."
                << hex64(region.base + window.end) << " targets="
                << target_names(targets, window.target_indices) << '\n';
      std::cout.flush();
      for (std::size_t offset = window.begin; offset + ksana::key_type::byte_size <= window.end;
           offset += options.stride) {
        ++candidates;
        if (candidates > options.max_candidates) {
          std::cout << "candidate limit reached\n";
          std::cout << "salt_windows=" << salt_hit_count << " candidates=" << candidates
                    << " found=" << reported_keys.size() << '\n';
          return reported_keys.empty() ? 2 : 0;
        }
        if (candidates % 50000 == 0) {
          std::cout << "  checked candidates=" << candidates << '\n';
          std::cout.flush();
        }
        const auto key = decode_masked_key(data, offset);
        const auto key_hex = key.to_hex();
        if (reported_keys.find(key_hex) != reported_keys.end()) {
          continue;
        }

        for (const auto target_index : window.target_indices) {
          if (!validate_target(targets[target_index], key)) {
            continue;
          }

          reported_keys.insert(key_hex);
          std::cout << "FOUND masked key at " << hex64(region.base + offset)
                    << " decoded_key=" << key_hex
                    << " matched=" << targets[target_index].path.filename().string() << '\n';
          for (std::size_t i = 0; i < targets.size(); ++i) {
            if (i == target_index) {
              continue;
            }
            if (validate_target(targets[i], key)) {
              std::cout << "  also matches " << targets[i].path.filename().string() << '\n';
            }
          }
        }
      }
      std::cout << "  window_done candidates=" << candidates
                << " new_found=" << (reported_keys.size() - found_before_window) << '\n';
      std::cout.flush();
      if (options.stop_after_first_window) {
        std::cout << "salt_windows=" << salt_hit_count << " candidates=" << candidates
                  << " found=" << reported_keys.size() << '\n';
        return reported_keys.empty() ? 2 : 0;
      }
    }
  }

  std::cout << "salt_windows=" << salt_hit_count << " candidates=" << candidates
            << " found=" << reported_keys.size() << '\n';
  return reported_keys.empty() ? 2 : 0;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}

#else

#include <iostream>

int main() {
  std::cerr << "find_weixin_masked_keys is Windows-only\n";
  return 1;
}

#endif
