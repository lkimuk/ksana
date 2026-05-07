#ifndef KSANA_CORE_IMAGE_KEY_FINDER_H
#define KSANA_CORE_IMAGE_KEY_FINDER_H

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ksana::core {

struct image_v2_key_candidate {
  std::vector<std::byte> aes_key;
  std::string source_hex;
  std::uint32_t process_id = 0;
  std::uintptr_t address = 0;
};

std::vector<image_v2_key_candidate> find_image_v2_keys();
std::vector<image_v2_key_candidate> find_image_v2_keys_for_images(
  const std::vector<std::filesystem::path>& encrypted_image_paths);
std::vector<image_v2_key_candidate> find_image_v2_keys_for_directory(
  const std::filesystem::path& input_dir, std::size_t max_probe_files = 8);

} // namespace ksana::core

#endif // KSANA_CORE_IMAGE_KEY_FINDER_H
