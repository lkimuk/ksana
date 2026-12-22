#include "../process_memory.h"

#ifdef _WIN32

#define NOMINMAX
// clang-format off
#include <windows.h>
#include <tlhelp32.h>
// clang-format on

#include <algorithm>
#include <cctype>
#include <cwctype>
#include <stdexcept>

namespace ksana::platform {

namespace {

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

class handle_guard {
public:
  explicit handle_guard(HANDLE handle) : handle_(handle) {
  }
  ~handle_guard() {
    if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(handle_);
    }
  }

  handle_guard(const handle_guard&) = delete;
  handle_guard& operator=(const handle_guard&) = delete;

  HANDLE get() const {
    return handle_;
  }

private:
  HANDLE handle_ = nullptr;
};

bool is_readable_protection(DWORD protect) {
  if ((protect & PAGE_GUARD) != 0 || (protect & PAGE_NOACCESS) != 0) {
    return false;
  }

  const DWORD base = protect & 0xff;
  return base == PAGE_READONLY || base == PAGE_READWRITE || base == PAGE_WRITECOPY ||
         base == PAGE_EXECUTE_READ || base == PAGE_EXECUTE_READWRITE ||
         base == PAGE_EXECUTE_WRITECOPY;
}

} // namespace

std::vector<process_info> find_processes_by_names(const std::vector<std::string>& image_names) {
  std::vector<std::string> wanted;
  wanted.reserve(image_names.size());
  for (const auto& image_name : image_names) {
    wanted.push_back(lower_ascii(image_name));
  }

  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("failed to create process snapshot");
  }

  PROCESSENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  std::vector<process_info> result;

  for (BOOL ok = Process32FirstW(snapshot.get(), &entry); ok;
    ok = Process32NextW(snapshot.get(), &entry)) {
    const std::string image_name = narrow_ascii(entry.szExeFile);
    const std::string lower_name = lower_ascii(image_name);

    if (std::find(wanted.begin(), wanted.end(), lower_name) == wanted.end()) {
      continue;
    }

    result.push_back(process_info {
      static_cast<std::uint32_t>(entry.th32ProcessID),
      image_name,
      0,
    });
  }

  return result;
}

bool process_has_module(std::uint32_t process_id, const std::string& module_name) {
  handle_guard snapshot(
    CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, process_id));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    return false;
  }

  MODULEENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  const std::string wanted = lower_ascii(module_name);
  for (BOOL ok = Module32FirstW(snapshot.get(), &entry); ok;
    ok = Module32NextW(snapshot.get(), &entry)) {
    if (lower_ascii(narrow_ascii(entry.szModule)) == wanted) {
      return true;
    }
  }
  return false;
}

std::vector<memory_region> list_readable_memory_regions(std::uint32_t process_id) {
  handle_guard process(OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, process_id));
  if (process.get() == nullptr) {
    return {};
  }

  std::vector<memory_region> regions;
  std::uintptr_t address = 0;
  MEMORY_BASIC_INFORMATION mbi {};

  while (VirtualQueryEx(process.get(), reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) ==
         sizeof(mbi)) {
    if (mbi.State == MEM_COMMIT && is_readable_protection(mbi.Protect) && mbi.RegionSize > 0 &&
        mbi.RegionSize < 500ull * 1024ull * 1024ull) {
      regions.push_back(memory_region {
        reinterpret_cast<std::uintptr_t>(mbi.BaseAddress),
        mbi.RegionSize,
      });
    }

    const auto next = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (next <= address) {
      break;
    }
    address = next;
  }

  return regions;
}

std::vector<std::byte> read_process_memory(
  std::uint32_t process_id, std::uintptr_t address, std::size_t size) {
  handle_guard process(OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, process_id));
  if (process.get() == nullptr || size == 0) {
    return {};
  }

  std::vector<std::byte> buffer(size);
  SIZE_T bytes_read = 0;
  if (!ReadProcessMemory(process.get(),
        reinterpret_cast<LPCVOID>(address),
        buffer.data(),
        buffer.size(),
        &bytes_read)) {
    return {};
  }

  buffer.resize(static_cast<std::size_t>(bytes_read));
  return buffer;
}

} // namespace ksana::platform

#else

namespace ksana::platform {

std::vector<process_info> find_processes_by_names(const std::vector<std::string>&) {
  return {};
}

bool process_has_module(std::uint32_t, const std::string&) {
  return false;
}

std::vector<memory_region> list_readable_memory_regions(std::uint32_t) {
  return {};
}

std::vector<std::byte> read_process_memory(std::uint32_t, std::uintptr_t, std::size_t) {
  return {};
}

} // namespace ksana::platform

#endif
