#include <ksana/core/image_resource.h>

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <memory>
#include <stdexcept>
#include <utility>

namespace ksana::core {

namespace {

class ascii_text {
public:
  static bool is_hex(char value) { return std::isxdigit(static_cast<unsigned char>(value)) != 0; }

  static char lower(char value) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
  }

  static std::string lower_copy(std::string_view text) {
    std::string output;
    output.reserve(text.size());
    for (const char value : text) {
      output.push_back(lower(value));
    }
    return output;
  }

  static bool equals_ignore_case(std::string_view lhs, std::string_view rhs) {
    return lhs.size() == rhs.size() &&
           std::equal(lhs.begin(), lhs.end(), rhs.begin(), [](char a, char b) {
             return lower(a) == lower(b);
           });
  }
};

class unique_md5_tokens {
public:
  void add(std::string_view token) {
    auto value = ascii_text::lower_copy(token);
    if (std::none_of(values_.begin(), values_.end(), [&](const std::string& existing) {
          return ascii_text::equals_ignore_case(existing, value);
        })) {
      values_.push_back(std::move(value));
    }
  }

  std::vector<std::string> take() { return std::move(values_); }

private:
  std::vector<std::string> values_;
};

class image_resource_matcher {
public:
  explicit image_resource_matcher(std::string_view image_md5)
    : image_md5_(ascii_text::lower_copy(image_md5)) {}

  image_resource_quality quality_for(const std::filesystem::path& path) const {
    const auto stem = ascii_text::lower_copy(path.stem().string());
    if (stem == image_md5_) {
      return image_resource_quality::original;
    }
    if (stem == image_md5_ + "_h") {
      return image_resource_quality::high;
    }
    if (stem == image_md5_ + "_t") {
      return image_resource_quality::thumb;
    }
    return image_resource_quality::unknown;
  }

  bool matches(const std::filesystem::path& path) const {
    return quality_for(path) != image_resource_quality::unknown;
  }

private:
  std::string image_md5_;
};

class hex_formatter {
public:
  static std::string bytes(const unsigned char* data, std::size_t size) {
    std::string output;
    output.reserve(size * 2);
    for (std::size_t index = 0; index < size; ++index) {
      output += std::format("{:02x}", data[index]);
    }
    return output;
  }
};

class evp_digest_context {
public:
  evp_digest_context() : context_(EVP_MD_CTX_new()) {
    if (context_ == nullptr) {
      throw std::runtime_error("failed to create md5 context");
    }
  }

  EVP_MD_CTX* get() const noexcept { return context_.get(); }

private:
  struct deleter {
    void operator()(EVP_MD_CTX* context) const noexcept { EVP_MD_CTX_free(context); }
  };

  std::unique_ptr<EVP_MD_CTX, deleter> context_;
};

class image_resource_ranker {
public:
  static int rank(image_resource_quality quality) {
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
};

class image_resource_finder {
public:
  explicit image_resource_finder(std::string_view image_md5) : matcher_(image_md5) {}

  std::vector<image_resource_candidate> find(const std::filesystem::path& root) const {
    std::vector<image_resource_candidate> candidates;
    append_from_root(root, candidates);
    return candidates;
  }

  std::vector<image_resource_candidate> find_with_user_root(
    const std::filesystem::path& attach_root,
    const std::filesystem::path& user_root) const {
    std::vector<image_resource_candidate> candidates;
    append_from_root(user_root, candidates);
    if (candidates.empty()) {
      append_from_root(attach_root, candidates);
    }
    return candidates;
  }

private:
  void append_from_root(const std::filesystem::path& root,
    std::vector<image_resource_candidate>& candidates) const {
    if (!std::filesystem::is_directory(root)) {
      return;
    }

    for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
      if (!entry.is_regular_file() || !matcher_.matches(entry.path())) {
        continue;
      }

      image_resource_candidate candidate {};
      candidate.path = entry.path();
      candidate.quality = matcher_.quality_for(entry.path());
      candidate.size = entry.file_size();
      candidates.push_back(std::move(candidate));
    }
  }

  image_resource_matcher matcher_;
};

} // namespace

std::string wechat_md5_hex(std::string_view text) {
  std::array<unsigned char, EVP_MAX_MD_SIZE> digest {};
  unsigned int digest_size = 0;

  const evp_digest_context context;

  const bool ok = EVP_DigestInit_ex(context.get(), EVP_md5(), nullptr) == 1 &&
                  EVP_DigestUpdate(context.get(), text.data(), text.size()) == 1 &&
                  EVP_DigestFinal_ex(context.get(), digest.data(), &digest_size) == 1;

  if (!ok) {
    throw std::runtime_error("failed to calculate md5");
  }

  return hex_formatter::bytes(digest.data(), digest_size);
}

std::filesystem::path image_attach_directory_for_username(
  const std::filesystem::path& attach_root, std::string_view username) {
  return attach_root / wechat_md5_hex(username);
}

std::vector<std::string> extract_image_md5s(std::string_view packed_info) {
  if (packed_info.size() < 32) {
    return {};
  }

  unique_md5_tokens values;
  for (std::size_t index = 0; index + 32 <= packed_info.size(); ++index) {
    const auto token = packed_info.substr(index, 32);
    if (!std::all_of(token.begin(), token.end(), ascii_text::is_hex)) {
      continue;
    }

    const bool left_boundary = index == 0 || !ascii_text::is_hex(packed_info[index - 1]);
    const bool right_boundary =
      index + 32 == packed_info.size() || !ascii_text::is_hex(packed_info[index + 32]);
    if (!left_boundary || !right_boundary) {
      continue;
    }

    values.add(token);
  }

  return values.take();
}

std::vector<std::string> extract_image_md5s(const std::vector<std::byte>& packed_info) {
  return extract_image_md5s(
    std::string_view(reinterpret_cast<const char*>(packed_info.data()), packed_info.size()));
}

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view image_md5) {
  return image_resource_finder(image_md5).find(attach_root);
}

std::vector<image_resource_candidate> find_image_resources(
  const std::filesystem::path& attach_root, std::string_view username, std::string_view image_md5) {
  const auto user_root = image_attach_directory_for_username(attach_root, username);
  return image_resource_finder(image_md5).find_with_user_root(attach_root, user_root);
}

std::optional<image_resource_candidate> select_preferred_image_resource(
  const std::vector<image_resource_candidate>& candidates) {
  if (candidates.empty()) {
    return std::nullopt;
  }

  return *std::max_element(
    candidates.begin(), candidates.end(), [](const auto& lhs, const auto& rhs) {
      const auto lhs_rank = image_resource_ranker::rank(lhs.quality);
      const auto rhs_rank = image_resource_ranker::rank(rhs.quality);
      if (lhs_rank != rhs_rank) {
        return lhs_rank < rhs_rank;
      }
      return lhs.size < rhs.size;
    });
}

} // namespace ksana::core
