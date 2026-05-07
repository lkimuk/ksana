#ifndef KSANA_KEY_HPP
#define KSANA_KEY_HPP

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace ksana {

template<std::size_t N, typename Tag = void>
class fixed_bytes {
public:
  static constexpr std::size_t byte_size = N;

  using value_type = std::array<std::byte, N>;
  using reference = value_type&;
  using const_reference = const value_type&;

public:
  constexpr fixed_bytes() = default;
  constexpr explicit fixed_bytes(const_reference bytes) : bytes_(bytes) {}

  [[nodiscard]] constexpr const_reference bytes() const noexcept { return bytes_; }
  [[nodiscard]] constexpr reference bytes() noexcept { return bytes_; }

  [[nodiscard]] constexpr const std::byte* data() const noexcept { return bytes_.data(); }
  [[nodiscard]] constexpr std::byte* data() noexcept { return bytes_.data(); }

  [[nodiscard]] constexpr std::size_t size() const noexcept { return N; }
  [[nodiscard]] static constexpr bool empty() noexcept { return N == 0; }

  [[nodiscard]] constexpr std::array<char, N * 2> to_hex_array() const noexcept {
    constexpr char digits[] = "0123456789abcdef";

    std::array<char, N * 2> result{};
    for (std::size_t i = 0; i < N; ++i) {
      const auto value = std::to_integer<unsigned int>(bytes_[i]);

      result[i * 2] = digits[(value >> 4) & 0x0f];
      result[i * 2 + 1] = digits[value & 0x0f];
    }

    return result;
  }

  [[nodiscard]] std::string to_hex() const {
    const auto hex = to_hex_array();
    return std::string(hex.begin(), hex.end());
  }

  [[nodiscard]] static std::optional<fixed_bytes> from_hex(std::string_view hex) {
    if (hex.size() != N * 2) {
      return std::nullopt;
    }

    fixed_bytes result;
    for (std::size_t i = 0; i < N; ++i) {
      auto byte = parse_hex_byte(hex.substr(i * 2, 2));
      if (!byte) {
        return std::nullopt;
      }

      result.bytes_[i] = *byte;
    }

    return result;
  }

  friend constexpr bool operator==(const fixed_bytes&, const fixed_bytes&) = default;

private:
  static std::optional<std::byte> parse_hex_byte(std::string_view hex) {
    if (hex.size() != 2) {
      return std::nullopt;
    }

    unsigned int value = 0;

    const auto* first = hex.data();
    const auto* last = hex.data() + hex.size();

    auto [ptr, ec] = std::from_chars(first, last, value, 16);

    if (ec != std::errc{} || ptr != last || value > 0xff) {
      return std::nullopt;
    }

    return static_cast<std::byte>(value);
  }

private:
  value_type bytes_{};
};

struct key_tag {};
struct salt_tag {};

using key_type = fixed_bytes<32, key_tag>;
using salt_type = fixed_bytes<16, salt_tag>;

struct key_candidate {
  key_type enc_key{};
  salt_type salt{};
  std::uint32_t process_id = 0;
  std::uintptr_t address = 0;
};

} // namespace ksana

#endif // KSANA_KEY_HPP
