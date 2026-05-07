#include <ksana/ksana.h>

#include <charconv>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::byte> parse_hex_byte(std::string_view text) {
  if (text.size() != 2) {
    return std::nullopt;
  }

  unsigned int value = 0;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value, 16);
  if (result.ec != std::errc{} || result.ptr != end || value > 0xff) {
    return std::nullopt;
  }

  return std::byte{static_cast<unsigned char>(value)};
}

std::optional<std::vector<std::byte>> parse_aes_key(std::string_view text) {
  std::vector<std::byte> key;
  if (text.size() == 16) {
    key.reserve(text.size());
    for (const char value : text) {
      key.push_back(std::byte{static_cast<unsigned char>(value)});
    }
    return key;
  }

  if (text.size() != 32) {
    return std::nullopt;
  }

  key.reserve(16);
  for (std::size_t index = 0; index < text.size(); index += 2) {
    auto byte = parse_hex_byte(text.substr(index, 2));
    if (!byte) {
      return std::nullopt;
    }
    key.push_back(*byte);
  }

  return key;
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: verify_images <image-file-or-directory> [output-dir] [v2-aes-key]\n";
    return 2;
  }

  const std::filesystem::path input_path(argv[1]);
  const std::filesystem::path output_dir =
    argc >= 3 ? std::filesystem::path(argv[2])
              : std::filesystem::current_path() / "build" / "image_verify_output";
  std::optional<std::vector<std::byte>> aes_key;
  if (argc >= 4) {
    aes_key = parse_aes_key(argv[3]);
    if (!aes_key) {
      std::cerr << "invalid v2 aes key: expected 16 ascii chars or 32 hex chars\n";
      return 2;
    }
  }

  if (std::filesystem::is_regular_file(input_path)) {
    auto result = aes_key ? ksana::core::decrypt_image_v2(input_path, output_dir, *aes_key)
                          : ksana::core::decrypt_image(input_path, output_dir);
    if (!result) {
      std::cerr << "unsupported image: " << input_path.string() << '\n';
      return 1;
    }

    std::cout << "decoded " << result->input_path.string() << " -> " << result->output_path.string()
              << '\n';
    return 0;
  }

  const auto results = aes_key ? ksana::core::decrypt_images(input_path, output_dir, *aes_key)
                               : ksana::core::decrypt_images(input_path, output_dir);
  std::cout << "decoded images: " << results.size() << '\n';
  for (const auto& result : results) {
    std::cout << "  " << std::filesystem::relative(result.input_path, input_path).string() << " -> "
              << std::filesystem::relative(result.output_path, output_dir).string() << '\n';
  }

  return results.empty() ? 1 : 0;
}
