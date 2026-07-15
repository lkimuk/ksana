#include "named_pipe.h"

#include <sddl.h>

#include <array>
#include <algorithm>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace ksana::bridge {
namespace {

class local_memory {
public:
  explicit local_memory(HLOCAL value = nullptr) : value_(value) {}
  local_memory(const local_memory&) = delete;
  local_memory& operator=(const local_memory&) = delete;
  ~local_memory() {
    if (value_ != nullptr) {
      LocalFree(value_);
    }
  }
  [[nodiscard]] HLOCAL get() const noexcept { return value_; }

private:
  HLOCAL value_;
};

std::wstring current_user_sid_string() {
  HANDLE raw_token = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &raw_token)) {
    throw std::runtime_error("OpenProcessToken failed: " + windows_error_message(GetLastError()));
  }
  win_handle token(raw_token);

  DWORD required = 0;
  GetTokenInformation(token.get(), TokenUser, nullptr, 0, &required);
  if (required == 0) {
    throw std::runtime_error("GetTokenInformation size query failed");
  }

  std::vector<std::byte> storage(required);
  if (!GetTokenInformation(token.get(), TokenUser, storage.data(), required, &required)) {
    throw std::runtime_error(
      "GetTokenInformation failed: " + windows_error_message(GetLastError()));
  }

  const auto* token_user = reinterpret_cast<const TOKEN_USER*>(storage.data());
  LPWSTR raw_sid = nullptr;
  if (!ConvertSidToStringSidW(token_user->User.Sid, &raw_sid)) {
    throw std::runtime_error(
      "ConvertSidToStringSidW failed: " + windows_error_message(GetLastError()));
  }
  local_memory sid_owner(raw_sid);
  return std::wstring(raw_sid);
}

void write_all(HANDLE pipe, std::span<const std::byte> bytes) {
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    DWORD written = 0;
    const auto remaining = static_cast<DWORD>(
      std::min<std::size_t>(bytes.size() - offset, std::numeric_limits<DWORD>::max()));
    if (!WriteFile(pipe, bytes.data() + offset, remaining, &written, nullptr) || written == 0) {
      throw std::runtime_error("WriteFile failed: " + windows_error_message(GetLastError()));
    }
    offset += written;
  }
}

void read_all(HANDLE pipe, std::span<std::byte> bytes) {
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    DWORD read = 0;
    const auto remaining = static_cast<DWORD>(
      std::min<std::size_t>(bytes.size() - offset, std::numeric_limits<DWORD>::max()));
    if (!ReadFile(pipe, bytes.data() + offset, remaining, &read, nullptr) || read == 0) {
      throw std::runtime_error("ReadFile failed: " + windows_error_message(GetLastError()));
    }
    offset += read;
  }
}

std::uint32_t read_u32(std::span<const std::byte> bytes) {
  std::uint32_t value = 0;
  for (std::size_t index = 0; index < 4; ++index) {
    value |= static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[index]))
             << (index * 8);
  }
  return value;
}

} // namespace

win_handle::win_handle(win_handle&& other) noexcept : handle_(other.release()) {}

win_handle& win_handle::operator=(win_handle&& other) noexcept {
  if (this != &other) {
    if (*this) {
      CloseHandle(handle_);
    }
    handle_ = other.release();
  }
  return *this;
}

win_handle::~win_handle() {
  if (*this) {
    CloseHandle(handle_);
  }
}

win_handle::operator bool() const noexcept {
  return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
}

HANDLE win_handle::release() noexcept {
  const auto value = handle_;
  handle_ = INVALID_HANDLE_VALUE;
  return value;
}

win_handle create_current_user_pipe_server(const std::wstring& pipe_name) {
  const auto sddl = L"D:P(A;;GA;;;SY)(A;;GA;;;" + current_user_sid_string() + L")";
  PSECURITY_DESCRIPTOR raw_descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
        sddl.c_str(), SDDL_REVISION_1, &raw_descriptor, nullptr)) {
    throw std::runtime_error("failed to create pipe ACL: " + windows_error_message(GetLastError()));
  }
  local_memory descriptor_owner(raw_descriptor);

  SECURITY_ATTRIBUTES attributes{};
  attributes.nLength = sizeof(attributes);
  attributes.lpSecurityDescriptor = raw_descriptor;

  const auto handle = CreateNamedPipeW(pipe_name.c_str(),
    PIPE_ACCESS_DUPLEX,
    PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
    1,
    static_cast<DWORD>(max_packet_payload + 64),
    static_cast<DWORD>(max_packet_payload + 64),
    0,
    &attributes);
  if (handle == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("CreateNamedPipeW failed: " + windows_error_message(GetLastError()));
  }
  return win_handle(handle);
}

win_handle connect_pipe_client(const std::wstring& pipe_name, DWORD timeout_ms) {
  if (!WaitNamedPipeW(pipe_name.c_str(), timeout_ms)) {
    throw std::runtime_error("adapter pipe unavailable: " + windows_error_message(GetLastError()));
  }
  const auto handle = CreateFileW(pipe_name.c_str(),
    GENERIC_READ | GENERIC_WRITE,
    0,
    nullptr,
    OPEN_EXISTING,
    FILE_ATTRIBUTE_NORMAL,
    nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    throw std::runtime_error("CreateFileW(pipe) failed: " + windows_error_message(GetLastError()));
  }
  return win_handle(handle);
}

void write_pipe_packet(HANDLE pipe, const packet& value) {
  const auto bytes = encode_packet(value);
  write_all(pipe, bytes);
}

packet read_pipe_packet(HANDLE pipe) {
  constexpr std::size_t header_size = 20;
  std::array<std::byte, header_size> header{};
  read_all(pipe, header);
  const auto payload_size = static_cast<std::size_t>(read_u32(std::span(header).subspan(8, 4)));
  if (payload_size > max_packet_payload) {
    throw std::runtime_error("incoming bridge packet exceeds payload limit");
  }
  std::vector<std::byte> bytes(header.begin(), header.end());
  bytes.resize(header_size + payload_size);
  read_all(pipe, std::span(bytes).subspan(header_size));
  return decode_packet(bytes);
}

std::string windows_error_message(DWORD error) {
  LPSTR raw = nullptr;
  const auto length = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
      FORMAT_MESSAGE_IGNORE_INSERTS,
    nullptr,
    error,
    0,
    reinterpret_cast<LPSTR>(&raw),
    0,
    nullptr);
  local_memory owner(raw);
  if (length == 0 || raw == nullptr) {
    return "Windows error " + std::to_string(error);
  }
  std::string message(raw, raw + length);
  while (!message.empty() && (message.back() == '\r' || message.back() == '\n')) {
    message.pop_back();
  }
  return message + " (" + std::to_string(error) + ')';
}

} // namespace ksana::bridge
