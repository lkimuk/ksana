#ifndef KSANA_CORE_IMAGE_RECOVERY_H
#define KSANA_CORE_IMAGE_RECOVERY_H

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <ksana/core/image_decryptor.h>
#include <ksana/core/image_resource.h>

namespace ksana::core {

struct image_message_resource {
  std::int64_t message_local_id = 0;
  std::string username;
  std::vector<std::byte> packed_info;
};

struct image_recovery_options {
  std::filesystem::path attach_root;
  std::filesystem::path output_dir;
  std::optional<std::vector<std::byte>> v2_aes_key;
  bool auto_find_v2_aes_key = true;
  std::byte v2_xor_key = std::byte{0x88};
};

struct image_recovery_result {
  std::int64_t message_local_id = 0;
  std::string username;
  std::string image_md5;
  std::optional<image_resource_candidate> resource;
  std::optional<image_decrypt_result> decrypted;
  std::string error;
};

std::vector<image_recovery_result> recover_images(
  const std::vector<image_message_resource>& messages, const image_recovery_options& options);

} // namespace ksana::core

#endif // KSANA_CORE_IMAGE_RECOVERY_H
