#ifdef _WIN32

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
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

struct process_entry {
  std::uint32_t pid = 0;
  std::string name;
};

struct breakpoint_spec {
  std::uint64_t rva = 0;
  std::string label;
};

struct module_info {
  std::uint64_t base = 0;
  std::uint32_t size = 0;
  std::string path;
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
      result.push_back(process_entry { entry.th32ProcessID, name });
    }
  }

  return result;
}

std::optional<module_info> find_module(std::uint32_t pid, std::string_view wanted_name) {
  handle_guard snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
  if (snapshot.get() == INVALID_HANDLE_VALUE) {
    return std::nullopt;
  }

  MODULEENTRY32W entry {};
  entry.dwSize = sizeof(entry);
  const auto wanted = lower_ascii(std::string(wanted_name));

  for (BOOL ok = Module32FirstW(snapshot.get(), &entry); ok;
       ok = Module32NextW(snapshot.get(), &entry)) {
    const auto name = narrow_ascii(entry.szModule);
    if (lower_ascii(name) == wanted) {
      return module_info {
        reinterpret_cast<std::uint64_t>(entry.modBaseAddr),
        entry.modBaseSize,
        narrow_ascii(entry.szExePath),
      };
    }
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
    for (int i = 0; i < 4; ++i) {
      if (addresses[i] != 0) {
        context.Dr7 |= 1ull << (i * 2);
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
  std::cout << (enabled ? "enabled" : "cleared") << " debug registers on " << ok_count
            << " threads";
  if (fail_count != 0) {
    std::cout << ", failed " << fail_count;
  }
  std::cout << '\n';
}

std::vector<std::byte> read_memory(HANDLE process, std::uint64_t address, std::size_t size) {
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

std::optional<std::uint64_t> read_u64(HANDLE process, std::uint64_t address) {
  const auto bytes = read_memory(process, address, sizeof(std::uint64_t));
  if (bytes.size() != sizeof(std::uint64_t)) {
    return std::nullopt;
  }
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    value |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(bytes[i])) << (i * 8);
  }
  return value;
}

std::optional<std::uint32_t> read_u32(HANDLE process, std::uint64_t address) {
  const auto bytes = read_memory(process, address, sizeof(std::uint32_t));
  if (bytes.size() != sizeof(std::uint32_t)) {
    return std::nullopt;
  }
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    value |= static_cast<std::uint32_t>(std::to_integer<unsigned char>(bytes[i])) << (i * 8);
  }
  return value;
}

void print_bytes(HANDLE process, std::string_view label, std::uint64_t address, std::size_t size) {
  const auto bytes = read_memory(process, address, size);
  std::cout << "    " << label << " " << hex64(address) << " [" << bytes.size() << "]:";
  for (std::byte byte : bytes) {
    std::cout << ' ' << std::setw(2) << std::setfill('0') << std::hex
              << std::to_integer<unsigned int>(byte);
  }
  std::cout << std::dec << std::setfill(' ') << '\n';

  if (bytes.size() >= 16) {
    const std::string ascii(reinterpret_cast<const char*>(bytes.data()),
      reinterpret_cast<const char*>(bytes.data()) + std::min<std::size_t>(bytes.size(), 32));
    if (ascii.find("SQLite format 3") != std::string::npos) {
      std::cout << "    marker: SQLite header visible\n";
    }
  }
}

const breakpoint_spec* match_breakpoint(
  const std::vector<breakpoint_spec>& specs, std::uint64_t rva) {
  for (const auto& spec : specs) {
    if (spec.rva == rva) {
      return &spec;
    }
  }
  return nullptr;
}

void dump_hit(HANDLE process,
  const module_info& module,
  const std::vector<breakpoint_spec>& specs,
  const DEBUG_EVENT& event) {
  const auto address =
    reinterpret_cast<std::uint64_t>(event.u.Exception.ExceptionRecord.ExceptionAddress);
  const auto rva = address - module.base;
  const auto* spec = match_breakpoint(specs, rva);

  handle_guard thread(OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME,
    FALSE,
    event.dwThreadId));
  CONTEXT context {};
  context.ContextFlags = CONTEXT_ALL;
  if (thread.get() == nullptr || !GetThreadContext(thread.get(), &context)) {
    std::cout << "hit " << hex64(rva) << " but failed to read thread context\n";
    return;
  }

  std::cout << "hit tid=" << event.dwThreadId << " rva=" << hex64(rva);
  if (spec != nullptr) {
    std::cout << " " << spec->label;
  }
  std::cout << " rip=" << hex64(context.Rip) << " rcx=" << hex64(context.Rcx)
            << " rdx=" << hex64(context.Rdx) << " r8=" << hex64(context.R8)
            << " r9=" << hex64(context.R9) << " rax=" << hex64(context.Rax)
            << " rsp=" << hex64(context.Rsp) << '\n';

  const auto payload_size = read_u32(process, context.Rsp + 0x20).value_or(0);
  const auto input = read_u64(process, context.Rsp + 0x28).value_or(0);
  const auto output_payload = read_u64(process, context.Rsp + 0x30).value_or(0);

  if (payload_size != 0 || input != 0 || output_payload != 0) {
    std::cout << "    stack payload_size=" << payload_size << " input=" << hex64(input)
              << " output_payload=" << hex64(output_payload) << '\n';
    if (input != 0) {
      print_bytes(process, "input", input, 64);
    }
    if (output_payload != 0) {
      print_bytes(process, "output_payload", output_payload, 64);
      if (output_payload > 16) {
        print_bytes(process, "output_page_candidate", output_payload - 16, 64);
      }
    }
  }
}

struct options {
  std::optional<std::uint32_t> pid;
  int max_hits = 24;
  int timeout_seconds = 45;
  std::vector<breakpoint_spec> breakpoints;
};

options parse_options(int argc, char** argv) {
  options result;
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--pid" && i + 1 < argc) {
      result.pid = parse_pid(argv[++i]);
    } else if (arg == "--max-hits" && i + 1 < argc) {
      result.max_hits = std::stoi(argv[++i]);
    } else if (arg == "--timeout" && i + 1 < argc) {
      result.timeout_seconds = std::stoi(argv[++i]);
    } else if (arg == "--break" && i + 1 < argc) {
      const std::string value(argv[++i]);
      const auto colon = value.find(':');
      breakpoint_spec spec {};
      spec.rva = parse_u64(colon == std::string::npos ? value : value.substr(0, colon));
      spec.label = colon == std::string::npos ? "custom" : value.substr(colon + 1);
      result.breakpoints.push_back(std::move(spec));
    } else {
      throw std::runtime_error(
        "usage: probe_weixin_sqlcipher [--pid PID] [--max-hits N] [--timeout S] "
        "[--break RVA:label]");
    }
  }
  if (result.breakpoints.size() > 4) {
    throw std::runtime_error("at most four hardware breakpoints are supported");
  }
  return result;
}

} // namespace

int main(int argc, char** argv) try {
  const auto opts = parse_options(argc, argv);
  std::uint32_t pid = 0;

  if (opts.pid) {
    pid = *opts.pid;
  } else {
    const auto processes = find_processes("Weixin.exe");
    if (processes.empty()) {
      throw std::runtime_error("Weixin.exe is not running");
    }
    pid = processes.front().pid;
  }

  const auto module = find_module(pid, "Weixin.dll");
  if (!module) {
    throw std::runtime_error("Weixin.dll not found in target process");
  }

  std::vector<breakpoint_spec> specs {
    { 0x5034f1e, "page_cipher_call_a_before" },
    { 0x5034f23, "page_cipher_call_a_after" },
    { 0x5034fcc, "page_cipher_call_b_before" },
    { 0x5034fd1, "page_cipher_call_b_after" },
  };
  if (!opts.breakpoints.empty()) {
    specs = opts.breakpoints;
  }

  std::array<std::uint64_t, 4> addresses {};
  for (std::size_t i = 0; i < specs.size(); ++i) {
    addresses[i] = module->base + specs[i].rva;
  }

  std::cout << "target pid=" << pid << '\n';
  std::cout << "Weixin.dll base=" << hex64(module->base) << " size=" << hex64(module->size)
            << " path=" << module->path << '\n';
  for (std::size_t i = 0; i < specs.size(); ++i) {
    std::cout << "breakpoint " << i << " " << specs[i].label << " rva="
              << hex64(specs[i].rva) << " va=" << hex64(addresses[i]) << '\n';
  }

  handle_guard process(OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid));
  if (process.get() == nullptr) {
    throw std::runtime_error("OpenProcess failed");
  }

  if (!DebugActiveProcess(pid)) {
    throw std::runtime_error("DebugActiveProcess failed");
  }
  DebugSetProcessKillOnExit(FALSE);

  bool attached = true;
  int hits = 0;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(opts.timeout_seconds);

  configure_process_threads(pid, addresses, true);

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
      if (code == EXCEPTION_SINGLE_STEP && address >= module->base &&
          address < module->base + module->size) {
        dump_hit(process.get(), *module, specs, event);
        ++hits;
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

  std::cout << "hits=" << hits << '\n';
  return hits == 0 ? 2 : 0;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}

#else

#include <iostream>

int main() {
  std::cerr << "probe_weixin_sqlcipher is Windows-only\n";
  return 1;
}

#endif
