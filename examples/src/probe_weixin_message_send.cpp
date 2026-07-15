#ifdef _WIN32

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <dbghelp.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

constexpr std::string_view supported_sha256 =
  "ab35cfbd7aa9514ec0530747cfc59cae9deb0dd46d953548d3cf01919c62a577";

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

struct bcrypt_algorithm_guard {
  BCRYPT_ALG_HANDLE handle = nullptr;
  ~bcrypt_algorithm_guard() {
    if (handle != nullptr) {
      BCryptCloseAlgorithmProvider(handle, 0);
    }
  }
};

struct bcrypt_hash_guard {
  BCRYPT_HASH_HANDLE handle = nullptr;
  ~bcrypt_hash_guard() {
    if (handle != nullptr) {
      BCryptDestroyHash(handle);
    }
  }
};

struct process_entry {
  std::uint32_t pid = 0;
  std::string name;
};

struct breakpoint_spec {
  std::uint64_t rva = 0;
  std::string label;
  std::uint64_t address = 0;
};

struct module_info {
  std::uint64_t base = 0;
  std::uint32_t size = 0;
  std::uint64_t code_begin = 0;
  std::uint64_t code_end = 0;
  std::wstring path;
};

std::string wide_to_utf8(std::wstring_view value) {
  if (value.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    nullptr,
    0,
    nullptr,
    nullptr);
  if (size <= 0) {
    return "<path-conversion-failed>";
  }
  std::string result(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    result.data(),
    size,
    nullptr,
    nullptr);
  return result;
}

std::string narrow_ascii(const wchar_t* value) {
  std::string result;
  while (*value != L'\0') {
    result.push_back(static_cast<char>(*value));
    ++value;
  }
  return result;
}

std::string lower_ascii(std::string value) {
  std::ranges::transform(value, value.begin(), [](unsigned char ch) {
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
  if (value.empty()) {
    return std::nullopt;
  }
  for (char ch : value) {
    if (ch < '0' || ch > '9') {
      return std::nullopt;
    }
    result = result * 10 + static_cast<std::uint32_t>(ch - '0');
  }
  return result;
}

std::uint64_t parse_u64(std::string_view value) {
  std::string text(value);
  std::size_t parsed = 0;
  const auto result = std::stoull(text, &parsed, 0);
  if (parsed != text.size()) {
    throw std::runtime_error("invalid integer: " + text);
  }
  return static_cast<std::uint64_t>(result);
}

std::vector<process_entry> find_processes(std::string_view wanted_name) {
  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("CreateToolhelp32Snapshot(process) failed");
  }

  std::vector<process_entry> result;
  PROCESSENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  const auto wanted = lower_ascii(std::string(wanted_name));
  for (BOOL ok = Process32FirstW(snapshot.get(), &entry); ok;
       ok = Process32NextW(snapshot.get(), &entry)) {
    const auto name = narrow_ascii(entry.szExeFile);
    if (lower_ascii(name) == wanted) {
      result.push_back({ entry.th32ProcessID, name });
    }
  }
  return result;
}

std::optional<module_info> find_module(std::uint32_t pid, std::string_view wanted_name) {
  HANDLE snapshot_handle = INVALID_HANDLE_VALUE;
  for (int attempt = 0; attempt < 20; ++attempt) {
    snapshot_handle = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot_handle != INVALID_HANDLE_VALUE || GetLastError() != ERROR_BAD_LENGTH) {
      break;
    }
    Sleep(10);
  }
  handle_guard snapshot(snapshot_handle);
  const auto wanted = lower_ascii(std::string(wanted_name));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    std::cerr << "module snapshot failed pid=" << pid << " error=" << GetLastError() << '\n';
    return std::nullopt;
  }

  MODULEENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  BOOL first = Module32FirstW(snapshot.get(), &entry);
  if (!first) {
    std::cerr << "module enumeration failed pid=" << pid << " error=" << GetLastError() << '\n';
  }
  for (BOOL ok = first; ok;
       ok = Module32NextW(snapshot.get(), &entry)) {
    if (lower_ascii(narrow_ascii(entry.szModule)) != wanted) {
      continue;
    }
    const auto base = reinterpret_cast<std::uint64_t>(entry.modBaseAddr);
    return module_info {
      .base = base,
      .size = entry.modBaseSize,
      .code_begin = base,
      .code_end = base + entry.modBaseSize,
      .path = entry.szExePath,
    };
  }
  return std::nullopt;
}

std::vector<std::uint32_t> list_threads(std::uint32_t pid) {
  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("CreateToolhelp32Snapshot(thread) failed");
  }

  std::vector<std::uint32_t> result;
  THREADENTRY32 entry {};
  entry.dwSize = sizeof(entry);
  for (BOOL ok = Thread32First(snapshot.get(), &entry); ok; ok = Thread32Next(snapshot.get(), &entry)) {
    if (entry.th32OwnerProcessID == pid) {
      result.push_back(entry.th32ThreadID);
    }
  }
  return result;
}

std::string sha256_file(const std::wstring& path) {
  bcrypt_algorithm_guard algorithm;
  if (BCryptOpenAlgorithmProvider(&algorithm.handle, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
    throw std::runtime_error("BCryptOpenAlgorithmProvider(SHA256) failed");
  }

  DWORD object_size = 0;
  DWORD hash_size = 0;
  DWORD returned = 0;
  if (BCryptGetProperty(algorithm.handle,
        BCRYPT_OBJECT_LENGTH,
        reinterpret_cast<PUCHAR>(&object_size),
        sizeof(object_size),
        &returned,
        0) < 0 ||
      BCryptGetProperty(algorithm.handle,
        BCRYPT_HASH_LENGTH,
        reinterpret_cast<PUCHAR>(&hash_size),
        sizeof(hash_size),
        &returned,
        0) < 0) {
    throw std::runtime_error("BCryptGetProperty failed");
  }

  std::vector<UCHAR> object(object_size);
  bcrypt_hash_guard hash;
  if (BCryptCreateHash(
        algorithm.handle, &hash.handle, object.data(), object_size, nullptr, 0, 0) < 0) {
    throw std::runtime_error("BCryptCreateHash failed");
  }

  std::ifstream input(std::filesystem::path(path), std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open Weixin.dll for hashing");
  }
  std::vector<char> buffer(1024 * 1024);
  while (input) {
    input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto count = input.gcount();
    if (count > 0 && BCryptHashData(hash.handle,
                       reinterpret_cast<PUCHAR>(buffer.data()),
                       static_cast<ULONG>(count),
                       0) < 0) {
      throw std::runtime_error("BCryptHashData failed");
    }
  }
  if (!input.eof()) {
    throw std::runtime_error("failed while reading Weixin.dll");
  }

  std::vector<UCHAR> digest(hash_size);
  if (BCryptFinishHash(hash.handle, digest.data(), hash_size, 0) < 0) {
    throw std::runtime_error("BCryptFinishHash failed");
  }
  std::ostringstream output;
  output << std::hex << std::setfill('0');
  for (const auto byte : digest) {
    output << std::setw(2) << static_cast<unsigned int>(byte);
  }
  return output.str();
}

std::vector<std::byte> read_memory(HANDLE process, std::uint64_t address, std::size_t size) {
  if (address < 0x10000 || address > 0x00007fffffffffffULL) {
    return {};
  }
  std::vector<std::byte> bytes(size);
  SIZE_T read = 0;
  if (!ReadProcessMemory(process,
        reinterpret_cast<LPCVOID>(address),
        bytes.data(),
        bytes.size(),
        &read)) {
    return {};
  }
  bytes.resize(static_cast<std::size_t>(read));
  return bytes;
}

template<typename T>
std::optional<T> read_scalar(HANDLE process, std::uint64_t address) {
  const auto bytes = read_memory(process, address, sizeof(T));
  if (bytes.size() != sizeof(T)) {
    return std::nullopt;
  }
  T value {};
  std::memcpy(&value, bytes.data(), sizeof(T));
  return value;
}

void update_code_range(HANDLE process, module_info& module) {
  const auto dos = read_scalar<IMAGE_DOS_HEADER>(process, module.base);
  if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) {
    return;
  }
  const auto nt = read_scalar<IMAGE_NT_HEADERS64>(process,
    module.base + static_cast<std::uint32_t>(dos->e_lfanew));
  if (!nt || nt->Signature != IMAGE_NT_SIGNATURE) {
    return;
  }
  module.code_begin = module.base + nt->OptionalHeader.BaseOfCode;
  module.code_end = module.code_begin + nt->OptionalHeader.SizeOfCode;
}

bool configure_thread_breakpoints(HANDLE thread,
  const std::array<std::uint64_t, 4>& addresses,
  bool enabled) {
  CONTEXT context {};
  context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
  if (!GetThreadContext(thread, &context)) {
    return false;
  }
  context.Dr0 = enabled ? addresses[0] : 0;
  context.Dr1 = enabled ? addresses[1] : 0;
  context.Dr2 = enabled ? addresses[2] : 0;
  context.Dr3 = enabled ? addresses[3] : 0;
  context.Dr6 = 0;
  context.Dr7 = 0;
  if (enabled) {
    for (int index = 0; index < 4; ++index) {
      if (addresses[static_cast<std::size_t>(index)] != 0) {
        context.Dr7 |= 1ULL << (index * 2);
      }
    }
  }
  return SetThreadContext(thread, &context) != FALSE;
}

bool configure_thread_breakpoints(std::uint32_t thread_id,
  const std::array<std::uint64_t, 4>& addresses,
  bool enabled) {
  handle_guard thread(OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME,
    FALSE,
    thread_id));
  if (thread.get() == nullptr) {
    return false;
  }
  const auto suspend_count = SuspendThread(thread.get());
  const bool suspended = suspend_count != static_cast<DWORD>(-1);
  const bool ok = configure_thread_breakpoints(thread.get(), addresses, enabled);
  if (suspended) {
    ResumeThread(thread.get());
  }
  return ok;
}

void configure_process_threads(std::uint32_t pid,
  const std::array<std::uint64_t, 4>& addresses,
  bool enabled) {
  int ok_count = 0;
  int fail_count = 0;
  for (const auto thread_id : list_threads(pid)) {
    if (configure_thread_breakpoints(thread_id, addresses, enabled)) {
      ++ok_count;
    } else {
      ++fail_count;
    }
  }
  std::cout << (enabled ? "armed" : "cleared") << " hardware breakpoints on " << ok_count
            << " threads";
  if (fail_count != 0) {
    std::cout << ", failed " << fail_count;
  }
  std::cout << '\n';
}

const breakpoint_spec* match_breakpoint(
  const std::vector<breakpoint_spec>& specs, std::uint64_t address) {
  const auto found = std::ranges::find_if(specs, [address](const auto& spec) {
    return spec.address == address;
  });
  return found == specs.end() ? nullptr : &*found;
}

bool contains_bytes(const std::vector<std::byte>& haystack, std::string_view needle) {
  if (needle.empty()) {
    return false;
  }
  return std::search(haystack.begin(),
           haystack.end(),
           reinterpret_cast<const std::byte*>(needle.data()),
           reinterpret_cast<const std::byte*>(needle.data() + needle.size())) != haystack.end();
}

std::vector<std::byte> utf16le(std::string_view utf8) {
  if (utf8.empty()) {
    return {};
  }
  const int length = MultiByteToWideChar(CP_UTF8,
    MB_ERR_INVALID_CHARS,
    utf8.data(),
    static_cast<int>(utf8.size()),
    nullptr,
    0);
  if (length <= 0) {
    return {};
  }
  std::wstring wide(static_cast<std::size_t>(length), L'\0');
  MultiByteToWideChar(CP_UTF8,
    MB_ERR_INVALID_CHARS,
    utf8.data(),
    static_cast<int>(utf8.size()),
    wide.data(),
    length);
  std::vector<std::byte> result(wide.size() * sizeof(wchar_t));
  std::memcpy(result.data(), wide.data(), result.size());
  return result;
}

bool contains_bytes(const std::vector<std::byte>& haystack, const std::vector<std::byte>& needle) {
  return !needle.empty() &&
         std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end()) != haystack.end();
}

std::vector<std::string> ascii_runs(const std::vector<std::byte>& bytes) {
  std::vector<std::string> result;
  std::string current;
  for (const auto byte : bytes) {
    const auto value = std::to_integer<unsigned char>(byte);
    if (value >= 0x20 && value <= 0x7e) {
      current.push_back(static_cast<char>(value));
    } else {
      if (current.size() >= 5) {
        result.push_back(current.substr(0, 96));
      }
      current.clear();
    }
  }
  if (current.size() >= 5) {
    result.push_back(current.substr(0, 96));
  }
  if (result.size() > 4) {
    result.resize(4);
  }
  return result;
}

struct expected_markers {
  std::string room;
  std::string text;
  std::vector<std::byte> room_utf16;
  std::vector<std::byte> text_utf16;
};

bool print_memory_candidate(HANDLE process,
  std::string_view label,
  std::uint64_t address,
  const expected_markers& expected,
  bool force = false) {
  const auto bytes = read_memory(process, address, 512);
  if (bytes.empty()) {
    return false;
  }
  const bool room_utf8 = contains_bytes(bytes, expected.room);
  const bool text_utf8 = contains_bytes(bytes, expected.text);
  const bool room_wide = contains_bytes(bytes, expected.room_utf16);
  const bool text_wide = contains_bytes(bytes, expected.text_utf16);
  const auto runs = ascii_runs(bytes);
  if (!force && !room_utf8 && !text_utf8 && !room_wide && !text_wide && runs.empty()) {
    return false;
  }

  std::cout << "    memory " << label << "=" << hex64(address);
  if (room_utf8 || room_wide) {
    std::cout << " [ROOM MATCH" << (room_wide ? " UTF16" : " UTF8") << ']';
  }
  if (text_utf8 || text_wide) {
    std::cout << " [TEXT MATCH" << (text_wide ? " UTF16" : " UTF8") << ']';
  }
  std::cout << '\n';
  for (const auto& run : runs) {
    std::cout << "      ascii " << std::quoted(run) << '\n';
  }
  std::cout << "      head";
  for (std::size_t index = 0; index < std::min<std::size_t>(bytes.size(), 64); ++index) {
    std::cout << ' ' << std::hex << std::setw(2) << std::setfill('0')
              << std::to_integer<unsigned int>(bytes[index]);
  }
  std::cout << std::dec << std::setfill(' ') << '\n';
  return true;
}

void inspect_argument(HANDLE process,
  std::string_view label,
  std::uint64_t address,
  const expected_markers& expected) {
  const auto object = read_memory(process, address, 256);
  if (object.empty()) {
    return;
  }
  const bool direct_printed = print_memory_candidate(process, label, address, expected);
  int indirect_printed = 0;
  for (std::size_t offset = 0; offset + sizeof(std::uint64_t) <= object.size();
       offset += sizeof(std::uint64_t)) {
    std::uint64_t pointer = 0;
    std::memcpy(&pointer, object.data() + offset, sizeof(pointer));
    if (pointer < 0x10000 || pointer > 0x00007fffffffffffULL) {
      continue;
    }
    std::ostringstream field;
    field << label << "+" << hex64(offset) << "->";
    if (print_memory_candidate(process, field.str(), pointer, expected)) {
      if (++indirect_printed >= (direct_printed ? 3 : 5)) {
        break;
      }
    }
  }
}

void print_call_stack(HANDLE process,
  HANDLE thread,
  const CONTEXT& source_context,
  const module_info& module) {
  CONTEXT context = source_context;
  STACKFRAME64 frame {};
  frame.AddrPC.Offset = context.Rip;
  frame.AddrPC.Mode = AddrModeFlat;
  frame.AddrFrame.Offset = context.Rbp;
  frame.AddrFrame.Mode = AddrModeFlat;
  frame.AddrStack.Offset = context.Rsp;
  frame.AddrStack.Mode = AddrModeFlat;

  std::cout << "    stack";
  std::set<std::uint64_t> seen;
  for (int depth = 0; depth < 24; ++depth) {
    const auto pc = frame.AddrPC.Offset;
    if (pc == 0 || !seen.insert(pc).second) {
      break;
    }
    std::cout << "\n      #" << depth << ' ';
    if (pc >= module.base && pc < module.base + module.size) {
      std::cout << "Weixin.dll+" << hex64(pc - module.base);
    } else {
      std::cout << hex64(pc);
    }
    if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64,
          process,
          thread,
          &frame,
          &context,
          nullptr,
          SymFunctionTableAccess64,
          SymGetModuleBase64,
          nullptr)) {
      break;
    }
  }
  std::cout << '\n';
}

std::wstring duplicated_handle_path(HANDLE process, std::uint64_t remote_handle_value) {
  HANDLE duplicate_value = nullptr;
  if (!DuplicateHandle(process,
        reinterpret_cast<HANDLE>(remote_handle_value),
        GetCurrentProcess(),
        &duplicate_value,
        0,
        FALSE,
        DUPLICATE_SAME_ACCESS)) {
    return {};
  }
  handle_guard duplicate(duplicate_value);
  std::vector<wchar_t> buffer(1024);
  while (true) {
    const DWORD length = GetFinalPathNameByHandleW(
      duplicate.get(), buffer.data(), static_cast<DWORD>(buffer.size()), FILE_NAME_NORMALIZED);
    if (length == 0) {
      return {};
    }
    if (length < buffer.size()) {
      return std::wstring(buffer.data(), length);
    }
    buffer.resize(static_cast<std::size_t>(length) + 1);
  }
}

bool is_message_database_path(std::wstring path) {
  std::ranges::transform(path, path.begin(), [](wchar_t ch) {
    return static_cast<wchar_t>(std::towlower(ch));
  });
  return path.find(L"\\db_storage\\message\\message_") != std::wstring::npos &&
         path.find(L".db") != std::wstring::npos;
}

bool dump_hit(HANDLE process,
  const module_info& module,
  const std::vector<breakpoint_spec>& specs,
  const expected_markers& expected,
  const DEBUG_EVENT& event) {
  const auto address =
    reinterpret_cast<std::uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress);
  const bool inside_weixin = address >= module.base && address < module.base + module.size;
  const auto rva = inside_weixin ? address - module.base : 0;
  const auto* spec = match_breakpoint(specs, address);

  handle_guard thread(OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME,
    FALSE,
    event.dwThreadId));
  CONTEXT context {};
  context.ContextFlags = CONTEXT_ALL;
  if (thread.get() == nullptr || !GetThreadContext(thread.get(), &context)) {
    std::cout << "hit " << hex64(address) << " but failed to read thread context\n";
    return false;
  }

  std::wstring target_path;
  if (spec != nullptr && spec->label.find("WriteFile") != std::string::npos) {
    target_path = duplicated_handle_path(process, context.Rcx);
    if (!is_message_database_path(target_path)) {
      return false;
    }
  }

  const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  std::tm local_time {};
  localtime_s(&local_time, &now);
  std::cout << "\nhit time=" << std::put_time(&local_time, "%H:%M:%S")
            << " tid=" << event.dwThreadId;
  if (inside_weixin) {
    std::cout << " rva=" << hex64(rva);
  } else {
    std::cout << " address=" << hex64(address);
  }
  if (spec != nullptr) {
    std::cout << " label=" << spec->label;
  }
  if (!target_path.empty()) {
    std::cout << " path=" << wide_to_utf8(target_path);
  }
  std::cout << "\n    rip=" << hex64(context.Rip) << " rsp=" << hex64(context.Rsp)
            << " rbp=" << hex64(context.Rbp) << " rax=" << hex64(context.Rax)
            << "\n    rcx=" << hex64(context.Rcx) << " rdx=" << hex64(context.Rdx)
            << " r8=" << hex64(context.R8) << " r9=" << hex64(context.R9)
            << " rsi=" << hex64(context.Rsi) << " rdi=" << hex64(context.Rdi) << '\n';

  print_call_stack(process, thread.get(), context, module);
  inspect_argument(process, "rcx", context.Rcx, expected);
  inspect_argument(process, "rdx", context.Rdx, expected);
  inspect_argument(process, "r8", context.R8, expected);
  inspect_argument(process, "r9", context.R9, expected);
  inspect_argument(process, "rsi", context.Rsi, expected);
  inspect_argument(process, "rdi", context.Rdi, expected);

  const auto stack = read_memory(process, context.Rsp, 0x300);
  int stack_objects = 0;
  for (std::size_t offset = 0; offset + sizeof(std::uint64_t) <= stack.size();
       offset += sizeof(std::uint64_t)) {
    std::uint64_t pointer = 0;
    std::memcpy(&pointer, stack.data() + offset, sizeof(pointer));
    if (pointer < 0x10000 || pointer > 0x00007fffffffffffULL ||
        (pointer >= module.code_begin && pointer < module.code_end)) {
      continue;
    }
    std::ostringstream label;
    label << "stack+" << hex64(offset) << "->";
    if (print_memory_candidate(process, label.str(), pointer, expected) && ++stack_objects >= 6) {
      break;
    }
  }
  return true;
}

std::optional<std::uint64_t> resolve_target_export(std::uint32_t pid,
  std::string_view target_module_name,
  const wchar_t* local_module_name,
  const char* export_name) {
  const auto target_module = find_module(pid, target_module_name);
  const auto local_module = GetModuleHandleW(local_module_name);
  const auto local_export =
    local_module == nullptr ? nullptr : GetProcAddress(local_module, export_name);
  if (!target_module || local_module == nullptr || local_export == nullptr) {
    return std::nullopt;
  }
  return target_module->base +
         (reinterpret_cast<std::uint64_t>(local_export) -
           reinterpret_cast<std::uint64_t>(local_module));
}

struct options {
  std::optional<std::uint32_t> pid;
  int max_hits = 12;
  int timeout_seconds = 30;
  int arm_delay_seconds = 3;
  bool allow_unsupported = false;
  bool verify_only = false;
  bool trace_message_writes = false;
  std::string expected_room;
  std::string expected_text;
  std::vector<breakpoint_spec> breakpoints;
};

options parse_options(int argc, char** argv) {
  options result;
  for (int index = 1; index < argc; ++index) {
    const std::string_view arg(argv[index]);
    if (arg == "--pid" && index + 1 < argc) {
      result.pid = parse_pid(argv[++index]);
      if (!result.pid) {
        throw std::runtime_error("invalid PID");
      }
    } else if (arg == "--max-hits" && index + 1 < argc) {
      result.max_hits = std::stoi(argv[++index]);
    } else if (arg == "--timeout" && index + 1 < argc) {
      result.timeout_seconds = std::stoi(argv[++index]);
    } else if (arg == "--arm-delay" && index + 1 < argc) {
      result.arm_delay_seconds = std::stoi(argv[++index]);
    } else if (arg == "--expect-room" && index + 1 < argc) {
      result.expected_room = argv[++index];
    } else if (arg == "--expect-text" && index + 1 < argc) {
      result.expected_text = argv[++index];
    } else if (arg == "--allow-unsupported") {
      result.allow_unsupported = true;
    } else if (arg == "--verify-only") {
      result.verify_only = true;
    } else if (arg == "--trace-message-writes") {
      result.trace_message_writes = true;
    } else if (arg == "--break" && index + 1 < argc) {
      const std::string value(argv[++index]);
      const auto colon = value.find(':');
      breakpoint_spec spec {};
      spec.rva = parse_u64(colon == std::string::npos ? value : value.substr(0, colon));
      spec.label = colon == std::string::npos ? "custom" : value.substr(colon + 1);
      result.breakpoints.push_back(std::move(spec));
    } else {
      throw std::runtime_error(
        "usage: probe_weixin_message_send [--pid PID] [--max-hits N] [--timeout S] "
        "[--arm-delay S] [--expect-room ID] [--expect-text TEXT] "
        "[--break RVA:label] [--trace-message-writes] [--allow-unsupported] [--verify-only]");
    }
  }
  if (result.max_hits <= 0 || result.timeout_seconds <= 0 || result.arm_delay_seconds < 0) {
    throw std::runtime_error("max-hits and timeout must be positive; arm-delay cannot be negative");
  }
  if (result.breakpoints.size() > 4) {
    throw std::runtime_error("at most four hardware breakpoints are supported");
  }
  if (result.trace_message_writes && !result.breakpoints.empty()) {
    throw std::runtime_error("--trace-message-writes cannot be combined with --break");
  }
  return result;
}

} // namespace

int main(int argc, char** argv) try {
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;
  const auto opts = parse_options(argc, argv);
  std::uint32_t pid = 0;
  std::optional<module_info> module;
  if (opts.pid) {
    pid = *opts.pid;
    module = find_module(pid, "Weixin.dll");
  } else {
    const auto processes = find_processes("Weixin.exe");
    if (processes.empty()) {
      throw std::runtime_error("Weixin.exe is not running");
    }
    for (const auto& process : processes) {
      auto candidate = find_module(process.pid, "Weixin.dll");
      if (candidate) {
        pid = process.pid;
        module = std::move(candidate);
        break;
      }
    }
  }

  if (!module) {
    throw std::runtime_error("no Weixin.exe process with Weixin.dll loaded was found");
  }

  std::cout << "target pid=" << pid << '\n';
  std::cout << "Weixin.dll base=" << hex64(module->base) << " size=" << hex64(module->size)
            << " path=" << wide_to_utf8(module->path) << '\n';
  const auto sha256 = lower_ascii(sha256_file(module->path));
  const bool fingerprint_match = sha256 == supported_sha256;
  std::cout << "sha256=" << sha256 << '\n';
  std::cout << "profile=" << (fingerprint_match ? "weixin-4.1.10.53 matched" : "unsupported")
            << '\n';
  if (!fingerprint_match && !opts.allow_unsupported) {
    throw std::runtime_error(
      "Weixin.dll fingerprint mismatch; use --allow-unsupported only for explicit research");
  }
  if (opts.verify_only) {
    std::cout << "verification only; debugger was not attached\n";
    return 0;
  }

  std::vector<breakpoint_spec> specs {
    { 0x5034f1e, "message-db-page-write-a" },
    { 0x5034fcc, "message-db-page-write-b" },
  };
  if (opts.trace_message_writes) {
    const auto nt_write_file =
      resolve_target_export(pid, "ntdll.dll", L"ntdll.dll", "NtWriteFile");
    const auto nt_write_file_gather =
      resolve_target_export(pid, "ntdll.dll", L"ntdll.dll", "NtWriteFileGather");
    const auto write_file =
      resolve_target_export(pid, "kernelbase.dll", L"kernelbase.dll", "WriteFile");
    const auto write_file_ex =
      resolve_target_export(pid, "kernelbase.dll", L"kernelbase.dll", "WriteFileEx");
    if (!nt_write_file || !nt_write_file_gather || !write_file || !write_file_ex) {
      throw std::runtime_error("failed to resolve one or more target file-write APIs");
    }
    specs = {
      {.rva = 0, .label = "kernelbase!WriteFile", .address = *write_file},
      {.rva = 0, .label = "kernelbase!WriteFileEx", .address = *write_file_ex},
      {.rva = 0, .label = "ntdll!NtWriteFile", .address = *nt_write_file},
      {.rva = 0, .label = "ntdll!NtWriteFileGather", .address = *nt_write_file_gather},
    };
  } else if (!opts.breakpoints.empty()) {
    specs = opts.breakpoints;
  }
  std::array<std::uint64_t, 4> addresses {};
  for (std::size_t index = 0; index < specs.size(); ++index) {
    if (specs[index].address == 0) {
      if (specs[index].rva >= module->size) {
        throw std::runtime_error(
          "breakpoint RVA is outside Weixin.dll: " + hex64(specs[index].rva));
      }
      specs[index].address = module->base + specs[index].rva;
    }
    addresses[index] = specs[index].address;
    std::cout << "breakpoint " << index << " " << specs[index].label;
    if (specs[index].rva != 0) {
      std::cout << " rva=" << hex64(specs[index].rva);
    }
    std::cout << " va=" << hex64(addresses[index]) << '\n';
  }

  expected_markers expected {
    .room = opts.expected_room,
    .text = opts.expected_text,
    .room_utf16 = utf16le(opts.expected_room),
    .text_utf16 = utf16le(opts.expected_text),
  };
  if (!expected.room.empty()) {
    std::cout << "room marker=" << std::quoted(expected.room) << '\n';
  }
  if (!expected.text.empty()) {
    std::cout << "text marker=" << std::quoted(expected.text) << '\n';
  }

  DWORD process_access = PROCESS_VM_READ | PROCESS_QUERY_INFORMATION;
  if (opts.trace_message_writes) {
    process_access |= PROCESS_DUP_HANDLE;
  }
  handle_guard process(OpenProcess(process_access, FALSE, pid));
  if (process.get() == nullptr) {
    throw std::runtime_error("OpenProcess failed");
  }
  update_code_range(process.get(), *module);

  if (opts.arm_delay_seconds > 0) {
    std::cout << "prepare the test chat now; attaching and arming in "
              << opts.arm_delay_seconds << " seconds. Send only after the armed message.\n";
    std::this_thread::sleep_for(std::chrono::seconds(opts.arm_delay_seconds));
  }
  if (!DebugActiveProcess(pid)) {
    throw std::runtime_error("DebugActiveProcess failed; run from an elevated console if required");
  }
  DebugSetProcessKillOnExit(FALSE);
  bool attached = true;

  SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME | SYMOPT_FAIL_CRITICAL_ERRORS);
  const bool symbols_ready = SymInitialize(process.get(), nullptr, FALSE) != FALSE;
  if (symbols_ready) {
    SymLoadModuleExW(process.get(),
      nullptr,
      module->path.c_str(),
      L"Weixin.dll",
      module->base,
      module->size,
      nullptr,
      0);
  }

  configure_process_threads(pid, addresses, true);
  std::cout << "armed; send exactly one low-rate text message in the prepared test chat\n";

  int hits = 0;
  std::map<std::string, int> hit_counts;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(opts.timeout_seconds);
  while (hits < opts.max_hits && std::chrono::steady_clock::now() < deadline) {
    DEBUG_EVENT event {};
    if (!WaitForDebugEvent(&event, 1000)) {
      continue;
    }

    DWORD continue_status = DBG_CONTINUE;
    if (event.dwDebugEventCode == CREATE_THREAD_DEBUG_EVENT) {
      configure_thread_breakpoints(event.u.CreateThread.hThread, addresses, true);
      if (event.u.CreateThread.hThread != nullptr) {
        CloseHandle(event.u.CreateThread.hThread);
      }
    } else if (event.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT) {
      configure_thread_breakpoints(event.u.CreateProcessInfo.hThread, addresses, true);
      if (event.u.CreateProcessInfo.hFile != nullptr) {
        CloseHandle(event.u.CreateProcessInfo.hFile);
      }
      if (event.u.CreateProcessInfo.hProcess != nullptr) {
        CloseHandle(event.u.CreateProcessInfo.hProcess);
      }
      if (event.u.CreateProcessInfo.hThread != nullptr) {
        CloseHandle(event.u.CreateProcessInfo.hThread);
      }
    } else if (event.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
      const auto code = event.u.Exception.ExceptionRecord.ExceptionCode;
      const auto address =
        reinterpret_cast<std::uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress);
      const auto* spec = match_breakpoint(specs, address);
      if (code == EXCEPTION_SINGLE_STEP && spec != nullptr) {
        if (dump_hit(process.get(), *module, specs, expected, event)) {
          ++hits;
          ++hit_counts[spec->label];
        }
      } else if (code == EXCEPTION_BREAKPOINT) {
        continue_status = DBG_CONTINUE;
      } else {
        continue_status = DBG_EXCEPTION_NOT_HANDLED;
      }
    } else if (event.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
      attached = false;
      ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE);
      break;
    }
    ContinueDebugEvent(event.dwProcessId, event.dwThreadId, continue_status);
  }

  configure_process_threads(pid, addresses, false);
  if (attached) {
    DebugActiveProcessStop(pid);
  }
  if (symbols_ready) {
    SymCleanup(process.get());
  }

  std::cout << "\nsummary hits=" << hits;
  for (const auto& [label, count] : hit_counts) {
    std::cout << " " << label << '=' << count;
  }
  std::cout << '\n';
  return hits == 0 ? 2 : 0;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}

#else

#include <iostream>

int main() {
  std::cerr << "probe_weixin_message_send is Windows-only\n";
  return 1;
}

#endif
