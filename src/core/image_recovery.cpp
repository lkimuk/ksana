#include <ksana/core/image_recovery.h>

#include <ksana/core/image_key_finder.h>

#include <utility>

namespace ksana::core {

namespace {

std::optional<image_decrypt_result> decrypt_resource(const image_resource_candidate& resource,
  const image_recovery_options& options,
  const std::optional<std::vector<std::byte>>& v2_aes_key) {
  if (v2_aes_key) {
    auto result =
      decrypt_image_v2(resource.path, options.output_dir, *v2_aes_key, options.v2_xor_key);
    if (result) {
      return result;
    }
  }

  return decrypt_image(resource.path, options.output_dir);
}

std::optional<std::vector<std::byte>> resolve_v2_aes_key(
  const image_recovery_options& options, const std::vector<image_resource_candidate>& resources) {
  if (options.v2_aes_key) {
    return options.v2_aes_key;
  }
  if (!options.auto_find_v2_aes_key) {
    return std::nullopt;
  }

  std::vector<std::filesystem::path> probes;
  for (const auto& resource : resources) {
    if (is_image_v2(resource.path)) {
      probes.push_back(resource.path);
      if (probes.size() >= 8) {
        break;
      }
    }
  }
  if (probes.empty()) {
    return std::nullopt;
  }

  const auto candidates = find_image_v2_keys_for_images(probes);
  if (candidates.empty()) {
    return std::nullopt;
  }

  return candidates.front().aes_key;
}

} // namespace

std::vector<image_recovery_result> recover_images(
  const std::vector<image_message_resource>& messages, const image_recovery_options& options) {
  std::vector<image_recovery_result> results;
  std::vector<image_resource_candidate> resolved_resources;

  for (const auto& message : messages) {
    const auto md5s = extract_image_md5s(message.packed_info);
    if (md5s.empty()) {
      image_recovery_result result{};
      result.message_local_id = message.message_local_id;
      result.username = message.username;
      result.error = "no image md5 found in packed_info";
      results.push_back(std::move(result));
      continue;
    }

    for (const auto& image_md5 : md5s) {
      image_recovery_result result{};
      result.message_local_id = message.message_local_id;
      result.username = message.username;
      result.image_md5 = image_md5;

      auto candidates = message.username.empty()
                          ? find_image_resources(options.attach_root, image_md5)
                          : find_image_resources(options.attach_root, message.username, image_md5);
      auto resource = select_preferred_image_resource(candidates);
      if (!resource) {
        result.error = "image resource file not found";
        results.push_back(std::move(result));
        continue;
      }

      result.resource = *resource;
      resolved_resources.push_back(*resource);
      results.push_back(std::move(result));
    }
  }

  const auto v2_aes_key = resolve_v2_aes_key(options, resolved_resources);
  for (auto& result : results) {
    if (!result.resource) {
      continue;
    }

    result.decrypted = decrypt_resource(*result.resource, options, v2_aes_key);
    if (result.decrypted) {
      result.error.clear();
    }
    else {
      result.error = "image resource found but decrypt failed";
    }
  }

  return results;
}

} // namespace ksana::core
