#ifndef KSANA_CORE_IMAGE_RESOURCE_H
#define KSANA_CORE_IMAGE_RESOURCE_H

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ksana::core {

enum class image_resource_quality {
  unknown = 0,
  thumb = 1,
  high = 2,
  original = 3,
};

struct image_resource_candidate {
  std::filesystem::path path;
  image_resource_quality quality = image_resource_quality::unknown;
  std::uintmax_t size = 0;
};

std::string wechat_md5_hex(std::string_view text);
std::filesystem::path image_attach_directory_for_username(
  const std::filesystem::path& attach_root, std::string_view username);

std::vector<std::string> extract_image_md5s(std::string_view packed_info);
std::vector<std::string> extract_image_md5s(const std::vector<std::byte>& packed_info);

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view image_md5);

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view username, std::string_view image_md5);

std::optional<image_resource_candidate> select_preferred_image_resource(
  const std::vector<image_resource_candidate>& candidates);

} // namespace ksana::core

#endif // KSANA_CORE_IMAGE_RESOURCE_H
