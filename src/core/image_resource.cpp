#include <ksana/core/image_resource.h>

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <stdexcept>

namespace ksana::core {

namespace {

bool is_hex_char(char value) { return std::isxdigit(static_cast<unsigned char>(value)) != 0; }

char lower_ascii(char value) {
  return static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
}

std::string to_lower_ascii(std::string_view text) {
  std::string output;
  output.reserve(text.size());
  for (const char value : text) {
    output.push_back(lower_ascii(value));
  }
  return output;
}

bool equals_ignore_case(std::string_view lhs, std::string_view rhs) {
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin(), [](char a, char b) {
           return lower_ascii(a) == lower_ascii(b);
         });
}

std::string bytes_to_hex(const unsigned char* data, std::size_t size) {
  std::string output;
  output.reserve(size * 2);
  for (std::size_t index = 0; index < size; ++index) {
    output += std::format("{:02x}", data[index]);
  }
  return output;
}

image_resource_quality detect_quality(
  const std::filesystem::path& path, std::string_view image_md5) {
  const auto stem = to_lower_ascii(path.stem().string());
  const auto md5 = to_lower_ascii(image_md5);
  if (stem == md5) {
    return image_resource_quality::original;
  }
  if (stem == md5 + "_h") {
    return image_resource_quality::high;
  }
  if (stem == md5 + "_t") {
    return image_resource_quality::thumb;
  }
  return image_resource_quality::unknown;
}

bool is_image_resource_name(const std::filesystem::path& path, std::string_view image_md5) {
  return detect_quality(path, image_md5) != image_resource_quality::unknown;
}

int quality_rank(image_resource_quality quality) {
  switch (quality) {
  case image_resource_quality::original:
    return 3;
  case image_resource_quality::high:
    return 2;
  case image_resource_quality::thumb:
    return 1;
  case image_resource_quality::unknown:
  default:
    return 0;
  }
}

void collect_image_resources_from_root(const std::filesystem::path& root,
  std::string_view image_md5,
  std::vector<image_resource_candidate>& candidates) {
  if (!std::filesystem::is_directory(root)) {
    return;
  }

  for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
    if (!entry.is_regular_file() || !is_image_resource_name(entry.path(), image_md5)) {
      continue;
    }

    image_resource_candidate candidate{};
    candidate.path = entry.path();
    candidate.quality = detect_quality(entry.path(), image_md5);
    candidate.size = entry.file_size();
    candidates.push_back(std::move(candidate));
  }
}

} // namespace

std::string wechat_md5_hex(std::string_view text) {
  std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
  unsigned int digest_size = 0;

  EVP_MD_CTX* context = EVP_MD_CTX_new();
  if (context == nullptr) {
    throw std::runtime_error("failed to create md5 context");
  }

  const bool ok = EVP_DigestInit_ex(context, EVP_md5(), nullptr) == 1 &&
                  EVP_DigestUpdate(context, text.data(), text.size()) == 1 &&
                  EVP_DigestFinal_ex(context, digest.data(), &digest_size) == 1;
  EVP_MD_CTX_free(context);

  if (!ok) {
    throw std::runtime_error("failed to calculate md5");
  }

  return bytes_to_hex(digest.data(), digest_size);
}

std::filesystem::path image_attach_directory_for_username(
  const std::filesystem::path& attach_root, std::string_view username) {
  return attach_root / wechat_md5_hex(username);
}

std::vector<std::string> extract_image_md5s(std::string_view packed_info) {
  std::vector<std::string> values;
  if (packed_info.size() < 32) {
    return values;
  }

  for (std::size_t index = 0; index + 32 <= packed_info.size(); ++index) {
    const auto token = packed_info.substr(index, 32);
    if (!std::all_of(token.begin(), token.end(), is_hex_char)) {
      continue;
    }

    const bool left_boundary = index == 0 || !is_hex_char(packed_info[index - 1]);
    const bool right_boundary =
      index + 32 == packed_info.size() || !is_hex_char(packed_info[index + 32]);
    if (!left_boundary || !right_boundary) {
      continue;
    }

    auto value = to_lower_ascii(token);
    if (std::none_of(values.begin(), values.end(), [&](const std::string& existing) {
          return equals_ignore_case(existing, value);
        })) {
      values.push_back(std::move(value));
    }
  }

  return values;
}

std::vector<std::string> extract_image_md5s(const std::vector<std::byte>& packed_info) {
  return extract_image_md5s(
    std::string_view(reinterpret_cast<const char*>(packed_info.data()), packed_info.size()));
}

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view image_md5) {
  std::vector<image_resource_candidate> candidates;
  collect_image_resources_from_root(attach_root, image_md5, candidates);
  return candidates;
}

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view username, std::string_view image_md5) {
  std::vector<image_resource_candidate> candidates;
  const auto user_root = image_attach_directory_for_username(attach_root, username);
  collect_image_resources_from_root(user_root, image_md5, candidates);
  if (candidates.empty()) {
    collect_image_resources_from_root(attach_root, image_md5, candidates);
  }
  return candidates;
}

std::optional<image_resource_candidate> select_preferred_image_resource(
  const std::vector<image_resource_candidate>& candidates) {
  if (candidates.empty()) {
    return std::nullopt;
  }

  return *std::max_element(
    candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
      const auto lhs_rank = quality_rank(lhs.quality);
      const auto rhs_rank = quality_rank(rhs.quality);
      if (lhs_rank != rhs_rank) {
        return lhs_rank < rhs_rank;
      }
      return lhs.size < rhs.size;
    });
}

} // namespace ksana::core
