#ifndef KSANA_EXPERIMENTAL_NAMED_PIPE_H
#define KSANA_EXPERIMENTAL_NAMED_PIPE_H

#include "bridge_protocol.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>

namespace ksana::bridge {

class win_handle {
public:
  win_handle() = default;
  explicit win_handle(HANDLE handle) : handle_(handle) {}
  win_handle(const win_handle&) = delete;
  win_handle& operator=(const win_handle&) = delete;
  win_handle(win_handle&& other) noexcept;
  win_handle& operator=(win_handle&& other) noexcept;
  ~win_handle();

  [[nodiscard]] HANDLE get() const noexcept { return handle_; }
  [[nodiscard]] explicit operator bool() const noexcept;
  HANDLE release() noexcept;

private:
  HANDLE handle_ = INVALID_HANDLE_VALUE;
};

win_handle create_current_user_pipe_server(const std::wstring& pipe_name);
win_handle connect_pipe_client(const std::wstring& pipe_name, DWORD timeout_ms);

void write_pipe_packet(HANDLE pipe, const packet& value);
packet read_pipe_packet(HANDLE pipe);

std::string windows_error_message(DWORD error);

} // namespace ksana::bridge

#endif
