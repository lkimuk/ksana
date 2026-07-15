#include "bridge_protocol.h"

#include <limits>
#include <stdexcept>
#include <string_view>

namespace ksana::bridge {
namespace {

class encoder {
public:
  void u8(std::uint8_t value) { bytes_.push_back(static_cast<std::byte>(value)); }

  void u16(std::uint16_t value) {
    for (int shift = 0; shift < 16; shift += 8) {
      bytes_.push_back(static_cast<std::byte>((value >> shift) & 0xff));
    }
  }

  void u32(std::uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) {
      bytes_.push_back(static_cast<std::byte>((value >> shift) & 0xff));
    }
  }

  void u64(std::uint64_t value) {
    for (int shift = 0; shift < 64; shift += 8) {
      bytes_.push_back(static_cast<std::byte>((value >> shift) & 0xff));
    }
  }

  void i32(std::int32_t value) { u32(static_cast<std::uint32_t>(value)); }

  void string(std::string_view value) {
    if (value.size() > std::numeric_limits<std::uint32_t>::max()) {
      throw std::runtime_error("bridge protocol string is too large");
    }
    u32(static_cast<std::uint32_t>(value.size()));
    for (const char byte : value) {
      bytes_.push_back(static_cast<std::byte>(static_cast<unsigned char>(byte)));
    }
  }

  void raw(std::span<const std::byte> value) {
    bytes_.insert(bytes_.end(), value.begin(), value.end());
  }

  std::vector<std::byte> take() { return std::move(bytes_); }

private:
  std::vector<std::byte> bytes_;
};

class decoder {
public:
  explicit decoder(std::span<const std::byte> bytes) : bytes_(bytes) {}

  std::uint8_t u8() {
    require(1);
    return std::to_integer<std::uint8_t>(bytes_[offset_++]);
  }

  std::uint16_t u16() {
    std::uint16_t value = 0;
    for (int shift = 0; shift < 16; shift += 8) {
      value |= static_cast<std::uint16_t>(u8()) << shift;
    }
    return value;
  }

  std::uint32_t u32() {
    std::uint32_t value = 0;
    for (int shift = 0; shift < 32; shift += 8) {
      value |= static_cast<std::uint32_t>(u8()) << shift;
    }
    return value;
  }

  std::uint64_t u64() {
    std::uint64_t value = 0;
    for (int shift = 0; shift < 64; shift += 8) {
      value |= static_cast<std::uint64_t>(u8()) << shift;
    }
    return value;
  }

  std::int32_t i32() { return static_cast<std::int32_t>(u32()); }

  std::string string() {
    const auto size = static_cast<std::size_t>(u32());
    require(size);
    const auto* begin = reinterpret_cast<const char*>(bytes_.data() + offset_);
    offset_ += size;
    return std::string(begin, begin + size);
  }

  std::vector<std::byte> remaining_bytes() {
    std::vector<std::byte> result(bytes_.begin() + static_cast<std::ptrdiff_t>(offset_), bytes_.end());
    offset_ = bytes_.size();
    return result;
  }

  void require_finished() const {
    if (offset_ != bytes_.size()) {
      throw std::runtime_error("bridge protocol payload has trailing bytes");
    }
  }

private:
  void require(std::size_t size) const {
    if (size > bytes_.size() - offset_) {
      throw std::runtime_error("truncated bridge protocol payload");
    }
  }

  std::span<const std::byte> bytes_;
  std::size_t offset_ = 0;
};

} // namespace

std::vector<std::byte> encode_packet(const packet& value) {
  if (value.payload.size() > max_packet_payload) {
    throw std::runtime_error("bridge packet payload exceeds limit");
  }

  encoder output;
  output.u32(protocol_magic);
  output.u16(protocol_version);
  output.u16(static_cast<std::uint16_t>(value.type));
  output.u32(static_cast<std::uint32_t>(value.payload.size()));
  output.u64(value.request_id);
  output.raw(value.payload);
  return output.take();
}

packet decode_packet(std::span<const std::byte> bytes) {
  decoder input(bytes);
  if (input.u32() != protocol_magic) {
    throw std::runtime_error("invalid bridge packet magic");
  }
  if (input.u16() != protocol_version) {
    throw std::runtime_error("unsupported bridge protocol version");
  }

  packet result;
  result.type = static_cast<packet_type>(input.u16());
  const auto payload_size = static_cast<std::size_t>(input.u32());
  if (payload_size > max_packet_payload) {
    throw std::runtime_error("bridge packet payload exceeds limit");
  }
  result.request_id = input.u64();
  result.payload = input.remaining_bytes();
  if (result.payload.size() != payload_size) {
    throw std::runtime_error("bridge packet payload size mismatch");
  }
  return result;
}

std::vector<std::byte> encode_adapter_hello(const adapter_hello& value) {
  encoder output;
  output.string(value.profile_id);
  output.string(value.module_path);
  output.string(value.module_sha256);
  output.u8(value.fingerprint_match ? 1 : 0);
  output.u8(value.send_available ? 1 : 0);
  return output.take();
}

adapter_hello decode_adapter_hello(std::span<const std::byte> payload) {
  decoder input(payload);
  adapter_hello result;
  result.profile_id = input.string();
  result.module_path = input.string();
  result.module_sha256 = input.string();
  result.fingerprint_match = input.u8() != 0;
  result.send_available = input.u8() != 0;
  input.require_finished();
  return result;
}

std::vector<std::byte> encode_send_text_request(const send_text_request& value) {
  encoder output;
  output.string(value.room_id);
  output.string(value.content);
  return output.take();
}

send_text_request decode_send_text_request(std::span<const std::byte> payload) {
  decoder input(payload);
  send_text_request result;
  result.room_id = input.string();
  result.content = input.string();
  input.require_finished();
  return result;
}

std::vector<std::byte> encode_send_text_result(const send_text_result& value) {
  encoder output;
  output.i32(value.code);
  output.string(value.detail);
  return output.take();
}

send_text_result decode_send_text_result(std::span<const std::byte> payload) {
  decoder input(payload);
  send_text_result result;
  result.code = input.i32();
  result.detail = input.string();
  input.require_finished();
  return result;
}

} // namespace ksana::bridge
