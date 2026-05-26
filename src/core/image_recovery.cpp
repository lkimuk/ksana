#include <ksana/core/image_recovery.h>

#include <ksana/core/image_key_finder.h>

#include <utility>

namespace ksana::core {

namespace {

class image_recovery_planner {
public:
  explicit image_recovery_planner(const image_recovery_options& options) : options_(options) {}

  void add_message(const image_message_resource& message) {
    const auto md5s = extract_image_md5s(message.packed_info);
    if (md5s.empty()) {
      auto result = base_result(message);
      result.error = "no image md5 found in packed_info";
      results_.push_back(std::move(result));
      return;
    }

    for (const auto& image_md5 : md5s) {
      add_image(message, image_md5);
    }
  }

  std::vector<image_recovery_result> recover() {
    const auto v2_aes_key = resolve_v2_aes_key();
    for (auto& result : results_) {
      if (!result.resource) {
        continue;
      }

      result.decrypted = decrypt_resource(*result.resource, v2_aes_key);
      result.error = result.decrypted ? "" : "image resource found but decrypt failed";
    }

    return std::move(results_);
  }

private:
  image_recovery_result base_result(const image_message_resource& message) const {
    image_recovery_result result {};
    result.message_local_id = message.message_local_id;
    result.username = message.username;
    return result;
  }

  std::vector<image_resource_candidate> find_candidates(
    const image_message_resource& message, std::string_view image_md5) const {
    if (message.username.empty()) {
      return find_image_resources(options_.attach_root, image_md5);
    }
    return find_image_resources(options_.attach_root, message.username, image_md5);
  }

  void add_image(const image_message_resource& message, const std::string& image_md5) {
    auto result = base_result(message);
    result.image_md5 = image_md5;

    auto resource = select_preferred_image_resource(find_candidates(message, image_md5));
    if (!resource) {
      result.error = "image resource file not found";
      results_.push_back(std::move(result));
      return;
    }

    result.resource = *resource;
    resolved_resources_.push_back(*resource);
    results_.push_back(std::move(result));
  }

  std::optional<image_decrypt_result> decrypt_resource(
    const image_resource_candidate& resource,
    const std::optional<std::vector<std::byte>>& v2_aes_key) const {
    if (v2_aes_key) {
      auto result =
        decrypt_image_v2(resource.path, options_.output_dir, *v2_aes_key, options_.v2_xor_key);
      if (result) {
        return result;
      }
    }

    return decrypt_image(resource.path, options_.output_dir);
  }

  std::optional<std::vector<std::byte>> resolve_v2_aes_key() const {
    if (options_.v2_aes_key) {
      return options_.v2_aes_key;
    }
    if (!options_.auto_find_v2_aes_key) {
      return std::nullopt;
    }

    const auto probes = v2_probe_paths();
    if (probes.empty()) {
      return std::nullopt;
    }

    const auto candidates = find_image_v2_keys_for_images(probes);
    if (candidates.empty()) {
      return std::nullopt;
    }

    return candidates.front().aes_key;
  }

  std::vector<std::filesystem::path> v2_probe_paths() const {
    std::vector<std::filesystem::path> probes;
    for (const auto& resource : resolved_resources_) {
      if (is_image_v2(resource.path)) {
        probes.push_back(resource.path);
        if (probes.size() >= 8) {
          break;
        }
      }
    }
    return probes;
  }

  const image_recovery_options& options_;
  std::vector<image_recovery_result> results_;
  std::vector<image_resource_candidate> resolved_resources_;
};

} // namespace

std::vector<image_recovery_result> recover_images(
  const std::vector<image_message_resource>& messages, const image_recovery_options& options) {
  image_recovery_planner planner(options);
  for (const auto& message : messages) {
    planner.add_message(message);
  }

  return planner.recover();
}

} // namespace ksana::core
