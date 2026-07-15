#include "adapter_client.h"

#include "named_pipe.h"

#include <stdexcept>
#include <utility>

namespace ksana::bridge {

adapter_client::adapter_client(std::wstring pipe_name) : pipe_name_(std::move(pipe_name)) {}

send_text_result adapter_client::send_text(
  const std::string& room_id, const std::string& content) {
  auto pipe = connect_pipe_client(pipe_name_, 1000);
  const auto hello_packet = read_pipe_packet(pipe.get());
  if (hello_packet.type != packet_type::hello) {
    throw std::runtime_error("adapter did not send a hello packet");
  }
  const auto hello = decode_adapter_hello(hello_packet.payload);
  if (!hello.fingerprint_match) {
    throw std::runtime_error("adapter rejected the loaded Weixin.dll fingerprint");
  }
  if (!hello.send_available) {
    throw std::runtime_error("adapter send path is not enabled for profile " + hello.profile_id);
  }

  const auto request_id = next_request_id_++;
  write_pipe_packet(pipe.get(), {
    .type = packet_type::send_text,
    .request_id = request_id,
    .payload = encode_send_text_request({.room_id = room_id, .content = content}),
  });
  const auto response = read_pipe_packet(pipe.get());
  if (response.type != packet_type::send_result || response.request_id != request_id) {
    throw std::runtime_error("adapter returned an unexpected response");
  }
  return decode_send_text_result(response.payload);
}

} // namespace ksana::bridge
