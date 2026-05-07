#ifndef KSANA_CORE_IMAGE_DECRYPTOR_H
#define KSANA_CORE_IMAGE_DECRYPTOR_H

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ksana::core {

enum class image_format {
  unknown,
  jpg,
  png,
  gif,
  webp,
  bmp,
  tif,
  hevc,
};

struct image_decrypt_result {
  std::filesystem::path input_path;
  std::filesystem::path output_path;
  image_format format = image_format::unknown;
  std::optional<std::byte> xor_key;
};

std::string image_format_extension(image_format format);
image_format detect_image_format(const std::vector<std::byte>& data);
std::optional<std::byte> detect_image_xor_key(const std::vector<std::byte>& data);
std::optional<std::byte> detect_image_xor_key(const std::filesystem::path& encrypted_path);
bool is_image_v2(const std::filesystem::path& encrypted_path);
bool validate_image_v2_key(const std::filesystem::path& encrypted_path,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key = std::byte{0x88});

std::optional<image_decrypt_result> decrypt_image(
  const std::filesystem::path& encrypted_path, const std::filesystem::path& output_dir);

std::optional<image_decrypt_result> decrypt_image(const std::filesystem::path& encrypted_path,
  const std::filesystem::path& output_dir,
  std::byte xor_key);

std::optional<image_decrypt_result> decrypt_image_v2(const std::filesystem::path& encrypted_path,
  const std::filesystem::path& output_dir,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key = std::byte{0x88});

std::vector<image_decrypt_result> decrypt_images(
  const std::filesystem::path& input_dir, const std::filesystem::path& output_dir);

std::vector<image_decrypt_result> decrypt_images(const std::filesystem::path& input_dir,
  const std::filesystem::path& output_dir,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key = std::byte{0x88});

} // namespace ksana::core

#endif // KSANA_CORE_IMAGE_DECRYPTOR_H
