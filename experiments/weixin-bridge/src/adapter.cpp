#include "bridge_protocol.h"
#include "named_pipe.h"
#include "weixin_fingerprint.h"

#include <windows.h>

#include <atomic>
#include <exception>
#include <stdexcept>
#include <string>

namespace {

std::atomic_bool stop_requested = false;
HANDLE worker_thread = nullptr;
constexpr wchar_t pipe_name[] = LR"(\\.\pipe\ksana-weixin-bridge-v1)";

void serve_client(HANDLE pipe, const ksana::bridge::weixin_fingerprint& fingerprint) {
  ksana::bridge::write_pipe_packet(pipe, {
    .type = ksana::bridge::packet_type::hello,
    .request_id = 0,
    .payload = ksana::bridge::encode_adapter_hello({
      .profile_id = fingerprint.profile_id,
      .module_path = fingerprint.module_path,
      .module_sha256 = fingerprint.sha256,
      .fingerprint_match = fingerprint.match,
      .send_available = false,
    }),
  });

  while (!stop_requested.load()) {
    const auto request = ksana::bridge::read_pipe_packet(pipe);
    if (request.type == ksana::bridge::packet_type::ping) {
      ksana::bridge::write_pipe_packet(pipe, {
        .type = ksana::bridge::packet_type::pong,
        .request_id = request.request_id,
      });
      continue;
    }
    if (request.type != ksana::bridge::packet_type::send_text) {
      throw std::runtime_error("unsupported adapter request type");
    }

    const auto message = ksana::bridge::decode_send_text_request(request.payload);
    const bool valid_room = !message.room_id.empty() && message.room_id.ends_with("@chatroom");
    const bool valid_content = !message.content.empty() && message.content.size() <= 64 * 1024;
    const auto result = valid_room && valid_content
                          ? ksana::bridge::send_text_result{
                              .code = -100,
                              .detail = "text-send path is not resolved for this profile",
                            }
                          : ksana::bridge::send_text_result{
                              .code = -101,
                              .detail = "invalid room or content",
                            };
    ksana::bridge::write_pipe_packet(pipe, {
      .type = ksana::bridge::packet_type::send_result,
      .request_id = request.request_id,
      .payload = ksana::bridge::encode_send_text_result(result),
    });
  }
}

DWORD WINAPI adapter_worker(void*) {
  const auto fingerprint = ksana::bridge::inspect_loaded_weixin();
  while (!stop_requested.load()) {
    try {
      auto pipe = ksana::bridge::create_current_user_pipe_server(pipe_name);
      const BOOL connected = ConnectNamedPipe(pipe.get(), nullptr)
                               ? TRUE
                               : GetLastError() == ERROR_PIPE_CONNECTED;
      if (!connected) {
        continue;
      }
      try {
        serve_client(pipe.get(), fingerprint);
      }
      catch (const std::exception&) {
      }
      DisconnectNamedPipe(pipe.get());
    }
    catch (const std::exception&) {
      Sleep(1000);
    }
  }
  return 0;
}

void start_adapter() {
  if (worker_thread != nullptr) {
    return;
  }
  stop_requested.store(false);
  worker_thread = CreateThread(nullptr, 0, adapter_worker, nullptr, 0, nullptr);
}

void stop_adapter(bool wait_for_exit) {
  stop_requested.store(true);
  if (worker_thread != nullptr) {
    CancelSynchronousIo(worker_thread);
    if (wait_for_exit) {
      WaitForSingleObject(worker_thread, 5000);
    }
    CloseHandle(worker_thread);
    worker_thread = nullptr;
  }
}

} // namespace

extern "C" __declspec(dllexport) void KsanaWeixinAdapterStart() { start_adapter(); }

extern "C" __declspec(dllexport) void KsanaWeixinAdapterStop() { stop_adapter(true); }

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    DisableThreadLibraryCalls(module);
    start_adapter();
  } else if (reason == DLL_PROCESS_DETACH) {
    stop_adapter(false);
  }
  return TRUE;
}
