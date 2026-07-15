#ifndef KSANA_EXPERIMENTAL_BRIDGE_PROTOCOL_H
#define KSANA_EXPERIMENTAL_BRIDGE_PROTOCOL_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace ksana::bridge {

constexpr std::uint32_t protocol_magic = 0x3142534b; // KSB1
constexpr std::uint16_t protocol_version = 1;
constexpr std::size_t max_packet_payload = 1024 * 1024;

enum class packet_type : std::uint16_t {
  hello = 1,
  send_text = 2,
  send_result = 3,
  ping = 4,
  pong = 5,
};

struct packet {
  packet_type type = packet_type::ping;
  std::uint64_t request_id = 0;
  std::vector<std::byte> payload;
};

struct adapter_hello {
  std::string profile_id;
  std::string module_path;
  std::string module_sha256;
  bool fingerprint_match = false;
  bool send_available = false;
};

struct send_text_request {
  std::string room_id;
  std::string content;
};

struct send_text_result {
  std::int32_t code = -1;
  std::string detail;

  [[nodiscard]] bool ok() const noexcept { return code == 0; }
};

std::vector<std::byte> encode_packet(const packet& value);
packet decode_packet(std::span<const std::byte> bytes);

std::vector<std::byte> encode_adapter_hello(const adapter_hello& value);
adapter_hello decode_adapter_hello(std::span<const std::byte> payload);

std::vector<std::byte> encode_send_text_request(const send_text_request& value);
send_text_request decode_send_text_request(std::span<const std::byte> payload);

std::vector<std::byte> encode_send_text_result(const send_text_result& value);
send_text_result decode_send_text_result(std::span<const std::byte> payload);

} // namespace ksana::bridge

#endif
