#include <ksana/core/image_key_finder.h>

#include <ksana/core/image_decryptor.h>

#include "../platform/process_memory.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <optional>
#include <set>

namespace ksana::core {

namespace {

class image_v2_key_search {
  using path_list_ref = std::reference_wrapper<const std::vector<std::filesystem::path>>;
  using process_id_list_ref = std::reference_wrapper<const std::vector<std::uint32_t>>;

public:
  static std::vector<image_v2_key_candidate> scan_processes(
    std::optional<path_list_ref> probe_paths,
    std::optional<process_id_list_ref> process_ids = std::nullopt) {
    constexpr std::size_t chunk_size = 8ull * 1024ull * 1024ull;
    constexpr std::size_t overlap_size = 31;
    std::vector<image_v2_key_candidate> candidates;
    std::set<std::string> seen_hex;
    const auto process_id_values = resolve_wechat_process_ids(process_ids);

    for (const auto process_id : process_id_values) {
      for (const auto& region : platform::list_readable_memory_regions(process_id)) {
        for (std::size_t offset = 0; offset < region.size; offset += chunk_size) {
          const auto read_offset = offset == 0 ? 0 : offset - overlap_size;
          const auto read_size = std::min(chunk_size + overlap_size, region.size - read_offset);
          const auto base_address = region.base_address + read_offset;
          const auto data = platform::read_process_memory(process_id, base_address, read_size);
          if (data.empty()) {
            continue;
          }

          auto found = scan_memory_buffer(data, base_address, process_id, seen_hex, probe_paths);
          candidates.insert(candidates.end(), found.begin(), found.end());
          if (probe_paths && !candidates.empty()) {
            return candidates;
          }
        }
      }
    }

    return candidates;
  }

  static std::vector<std::filesystem::path> collect_probe_images(
    const std::filesystem::path& input_dir, std::size_t max_probe_files) {
    std::vector<std::filesystem::path> paths;
    if (!std::filesystem::is_directory(input_dir) || max_probe_files == 0) {
      return paths;
    }

    for (const auto& entry : std::filesystem::recursive_directory_iterator(input_dir)) {
      if (!entry.is_regular_file() || !is_candidate_path(entry.path())) {
        continue;
      }

      if (is_image_v2(entry.path())) {
        paths.push_back(entry.path());
        if (paths.size() >= max_probe_files) {
          break;
        }
      }
    }

    return paths;
  }

  static std::vector<std::filesystem::path> collect_probe_images(
    const std::vector<std::filesystem::path>& encrypted_image_paths,
    std::size_t max_probe_files) {
    std::vector<std::filesystem::path> probe_paths;
    if (max_probe_files == 0) {
      return probe_paths;
    }

    for (const auto& path : encrypted_image_paths) {
      if (!std::filesystem::is_regular_file(path) || !is_image_v2(path)) {
        continue;
      }

      probe_paths.push_back(path);
      if (probe_paths.size() >= max_probe_files) {
        break;
      }
    }

    return probe_paths;
  }

private:
  static bool is_hex_byte(std::byte value) {
  return std::isxdigit(std::to_integer<unsigned char>(value)) != 0;
}

  static bool is_candidate_path(const std::filesystem::path& path) {
  const auto extension = path.extension().string();
  return extension == ".dat" || extension == ".thumb" || extension.empty();
}

  static std::vector<std::byte> ascii_key_from_hex(std::string_view hex) {
  std::vector<std::byte> key;
  key.reserve(16);
  for (std::size_t index = 0; index < 16; ++index) {
    key.push_back(std::byte{static_cast<unsigned char>(hex[index])});
  }
  return key;
}

  static bool validates_probe_images(const image_v2_key_candidate& candidate,
  const std::vector<std::filesystem::path>& encrypted_image_paths) {
  return std::all_of(encrypted_image_paths.begin(),
    encrypted_image_paths.end(),
    [&](const auto& path) { return validate_image_v2_key(path, candidate.aes_key); });
}

  static std::vector<image_v2_key_candidate> scan_memory_buffer(
  const std::vector<std::byte>& data,
  std::uintptr_t base_address,
  std::uint32_t process_id,
  std::set<std::string>& seen_hex,
  std::optional<path_list_ref> probe_paths) {
  std::vector<image_v2_key_candidate> candidates;

  for (std::size_t index = 0; index + 32 <= data.size(); ++index) {
    if (!is_hex_byte(data[index])) {
      continue;
    }

    bool all_hex = true;
    for (std::size_t offset = 0; offset < 32; ++offset) {
      if (!is_hex_byte(data[index + offset])) {
        all_hex = false;
        break;
      }
    }
    if (!all_hex) {
      continue;
    }

    const bool left_boundary = index == 0 || !is_hex_byte(data[index - 1]);
    const bool right_boundary = index + 32 == data.size() || !is_hex_byte(data[index + 32]);
    if (!left_boundary || !right_boundary) {
      continue;
    }

    const std::string source_hex(reinterpret_cast<const char*>(data.data() + index), 32);
    if (!seen_hex.insert(source_hex).second) {
      index += 31;
      continue;
    }

    image_v2_key_candidate candidate{};
    candidate.aes_key = ascii_key_from_hex(source_hex);
    candidate.source_hex = source_hex;
    candidate.process_id = process_id;
    candidate.address = base_address + index;

    if (!probe_paths || validates_probe_images(candidate, probe_paths->get())) {
      candidates.push_back(std::move(candidate));
    }
    index += 31;
  }

  return candidates;
}

  static std::vector<std::uint32_t> resolve_wechat_process_ids(
  std::optional<process_id_list_ref> process_ids) {
  if (process_ids) {
    return process_ids->get();
  }

  std::vector<std::uint32_t> process_id_values;
  const auto processes = platform::find_processes_by_names({"Weixin.exe", "WeChat.exe"});
  for (const auto& process : processes) {
    process_id_values.push_back(process.process_id);
  }
  return process_id_values;
}

};
} // namespace

std::vector<image_v2_key_candidate> find_image_v2_keys() {
  return image_v2_key_search::scan_processes(std::nullopt);
}

std::vector<image_v2_key_candidate> find_image_v2_keys_for_images(
  const std::vector<std::filesystem::path>& encrypted_image_paths) {
  const auto probe_paths = image_v2_key_search::collect_probe_images(encrypted_image_paths, 3);
  if (probe_paths.empty()) {
    return {};
  }

  return image_v2_key_search::scan_processes(std::cref(probe_paths));
}

std::vector<image_v2_key_candidate> find_image_v2_keys_for_images(
  const std::vector<std::filesystem::path>& encrypted_image_paths,
  const std::vector<std::uint32_t>& process_ids) {
  const auto probe_paths = image_v2_key_search::collect_probe_images(encrypted_image_paths, 1);
  if (probe_paths.empty()) {
    return {};
  }

  return image_v2_key_search::scan_processes(std::cref(probe_paths), std::cref(process_ids));
}

std::vector<image_v2_key_candidate> find_image_v2_keys_for_directory(
  const std::filesystem::path& input_dir, std::size_t max_probe_files) {
  return find_image_v2_keys_for_images(
    image_v2_key_search::collect_probe_images(input_dir, max_probe_files));
}

} // namespace ksana::core
