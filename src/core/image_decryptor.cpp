#include <ksana/core/image_decryptor.h>

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <utility>

namespace ksana::core {

namespace {

struct image_signature {
  image_format format = image_format::unknown;
  std::vector<std::byte> magic;
  std::size_t offset = 0;
};

const image_signature jpg_signature{
  image_format::jpg, {std::byte{0xff}, std::byte{0xd8}, std::byte{0xff}}, 0};
const image_signature png_signature{image_format::png,
  {std::byte{0x89},
    std::byte{0x50},
    std::byte{0x4e},
    std::byte{0x47},
    std::byte{0x0d},
    std::byte{0x0a},
    std::byte{0x1a},
    std::byte{0x0a}},
  0};
const image_signature gif_signature{
  image_format::gif, {std::byte{'G'}, std::byte{'I'}, std::byte{'F'}, std::byte{'8'}}, 0};
const image_signature webp_riff_signature{
  image_format::webp, {std::byte{'R'}, std::byte{'I'}, std::byte{'F'}, std::byte{'F'}}, 0};
const image_signature webp_marker_signature{
  image_format::webp, {std::byte{'W'}, std::byte{'E'}, std::byte{'B'}, std::byte{'P'}}, 8};
const image_signature bmp_signature{image_format::bmp, {std::byte{'B'}, std::byte{'M'}}, 0};
const image_signature tif_le_signature{
  image_format::tif, {std::byte{'I'}, std::byte{'I'}, std::byte{0x2a}, std::byte{0x00}}, 0};
const image_signature tif_be_signature{
  image_format::tif, {std::byte{'M'}, std::byte{'M'}, std::byte{0x00}, std::byte{0x2a}}, 0};
const image_signature hevc_signature{
  image_format::hevc, {std::byte{'w'}, std::byte{'x'}, std::byte{'g'}, std::byte{'f'}}, 0};

const std::array<image_signature, 9> signatures{jpg_signature,
  png_signature,
  gif_signature,
  webp_riff_signature,
  webp_marker_signature,
  bmp_signature,
  tif_le_signature,
  tif_be_signature,
  hevc_signature};

const std::array<std::byte, 6> v1_magic{std::byte{0x07},
  std::byte{0x08},
  std::byte{'V'},
  std::byte{'1'},
  std::byte{0x08},
  std::byte{0x07}};
const std::array<std::byte, 6> v2_magic{std::byte{0x07},
  std::byte{0x08},
  std::byte{'V'},
  std::byte{'2'},
  std::byte{0x08},
  std::byte{0x07}};
const std::array<std::byte, 16> v1_aes_key{std::byte{'c'},
  std::byte{'f'},
  std::byte{'c'},
  std::byte{'d'},
  std::byte{'2'},
  std::byte{'0'},
  std::byte{'8'},
  std::byte{'4'},
  std::byte{'9'},
  std::byte{'5'},
  std::byte{'d'},
  std::byte{'5'},
  std::byte{'6'},
  std::byte{'5'},
  std::byte{'e'},
  std::byte{'f'}};
constexpr std::size_t versioned_header_size = 15;
constexpr std::size_t bmp_header_probe_size = 14;

class evp_cipher_context {
public:
  evp_cipher_context() : context_(EVP_CIPHER_CTX_new()) {
    if (context_ == nullptr) {
      throw std::runtime_error("failed to create image aes context");
    }
  }

  EVP_CIPHER_CTX* get() const noexcept { return context_.get(); }

private:
  struct deleter {
    void operator()(EVP_CIPHER_CTX* context) const noexcept { EVP_CIPHER_CTX_free(context); }
  };

  std::unique_ptr<EVP_CIPHER_CTX, deleter> context_;
};

struct image_decrypt_options {
  std::optional<std::reference_wrapper<const std::vector<std::byte>>> aes_key;
  std::byte xor_key = std::byte{0x88};
};

class image_file {
public:
  explicit image_file(const std::filesystem::path& path) : bytes_(read(path)) {}

  const std::vector<std::byte>& bytes() const noexcept { return bytes_; }

  bool has_prefix(const std::array<std::byte, 6>& prefix) const {
    return bytes_.size() >= prefix.size() &&
           std::equal(prefix.begin(), prefix.end(), bytes_.begin());
  }

  static std::vector<std::byte> read(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) {
      throw std::runtime_error("failed to open image file");
    }

    const auto size = input.tellg();
    if (size <= 0) {
      return {};
    }

    std::vector<std::byte> data(static_cast<std::size_t>(size));
    input.seekg(0);
    input.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!input) {
      throw std::runtime_error("failed to read image file");
    }
    return data;
  }

  static void write(const std::filesystem::path& path, const std::vector<std::byte>& data) {
    if (path.has_parent_path()) {
      std::filesystem::create_directories(path.parent_path());
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
      throw std::runtime_error("failed to open output image file");
    }

    output.write(
      reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!output) {
      throw std::runtime_error("failed to write output image file");
    }
  }

private:
  std::vector<std::byte> bytes_;
};

bool matches_magic(const std::vector<std::byte>& data, const image_signature& signature) {
  if (data.size() < signature.offset + signature.magic.size()) {
    return false;
  }

  return std::equal(
    signature.magic.begin(), signature.magic.end(), data.begin() + signature.offset);
}

bool has_prefix(const std::vector<std::byte>& data, const std::array<std::byte, 6>& prefix) {
  return data.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), data.begin());
}

std::uint32_t read_little_u32(const std::vector<std::byte>& data, std::size_t offset) {
  if (data.size() < offset + 4) {
    throw std::runtime_error("invalid image header");
  }

  return std::to_integer<std::uint32_t>(data[offset]) |
         (std::to_integer<std::uint32_t>(data[offset + 1]) << 8) |
         (std::to_integer<std::uint32_t>(data[offset + 2]) << 16) |
         (std::to_integer<std::uint32_t>(data[offset + 3]) << 24);
}

bool is_valid_bmp_header(const std::vector<std::byte>& data) {
  if (!matches_magic(data, bmp_signature) || data.size() < bmp_header_probe_size) {
    return false;
  }

  const auto file_size = read_little_u32(data, 2);
  const auto pixel_offset = read_little_u32(data, 10);
  return file_size >= bmp_header_probe_size && pixel_offset >= bmp_header_probe_size &&
         (data.size() < file_size || file_size == data.size());
}

std::vector<std::byte> xor_prefix(
  const std::vector<std::byte>& data, std::byte xor_key, std::size_t count) {
  const auto size = std::min(data.size(), count);
  std::vector<std::byte> output(data.begin(), data.begin() + static_cast<std::ptrdiff_t>(size));
  for (auto& byte : output) {
    byte ^= xor_key;
  }
  return output;
}

std::size_t padded_aes_size(std::uint32_t aes_size) {
  return (static_cast<std::size_t>(aes_size) / 16 + 1) * 16;
}

std::vector<std::byte> aes_128_ecb_decrypt(
  const std::vector<std::byte>& encrypted, const std::vector<std::byte>& aes_key) {
  if (aes_key.size() != 16) {
    throw std::runtime_error("image aes key must be 16 bytes");
  }

  const evp_cipher_context context;

  std::vector<std::byte> decrypted(encrypted.size() + 16);
  int output_size = 0;
  int final_size = 0;
  const bool ok =
    EVP_DecryptInit_ex(context.get(),
      EVP_aes_128_ecb(),
      nullptr,
      reinterpret_cast<const unsigned char*>(aes_key.data()),
      nullptr) == 1 &&
    EVP_DecryptUpdate(context.get(),
      reinterpret_cast<unsigned char*>(decrypted.data()),
      &output_size,
      reinterpret_cast<const unsigned char*>(encrypted.data()),
      static_cast<int>(encrypted.size())) == 1 &&
    EVP_DecryptFinal_ex(
      context.get(), reinterpret_cast<unsigned char*>(decrypted.data()) + output_size, &final_size) ==
      1;

  if (!ok) {
    throw std::runtime_error("failed to decrypt versioned image aes data");
  }

  decrypted.resize(static_cast<std::size_t>(output_size + final_size));
  return decrypted;
}

std::vector<std::byte> decrypt_versioned_image_bytes(
  const std::vector<std::byte>& data, const std::vector<std::byte>& aes_key, std::byte xor_key) {
  const auto aes_size = read_little_u32(data, 6);
  const auto xor_size = read_little_u32(data, 10);
  const auto encrypted_aes_size = padded_aes_size(aes_size);
  const auto encrypted_aes_offset = versioned_header_size;
  const auto raw_offset = encrypted_aes_offset + encrypted_aes_size;

  if (data.size() < versioned_header_size + encrypted_aes_size + xor_size) {
    throw std::runtime_error("invalid versioned image size");
  }

  const auto raw_size = data.size() - versioned_header_size - encrypted_aes_size - xor_size;
  const auto xor_offset = raw_offset + raw_size;
  std::vector<std::byte> encrypted_aes(
    data.begin() + static_cast<std::ptrdiff_t>(encrypted_aes_offset),
    data.begin() + static_cast<std::ptrdiff_t>(raw_offset));
  auto decrypted = aes_128_ecb_decrypt(encrypted_aes, aes_key);
  decrypted.resize(aes_size);

  decrypted.insert(decrypted.end(),
    data.begin() + static_cast<std::ptrdiff_t>(raw_offset),
    data.begin() + static_cast<std::ptrdiff_t>(xor_offset));

  for (std::size_t i = 0; i < xor_size; ++i) {
    decrypted.push_back(data[xor_offset + i] ^ xor_key);
  }

  return decrypted;
}

bool matches_xor_magic(
  const std::vector<std::byte>& data, const image_signature& signature, std::byte xor_key) {
  if (data.size() < signature.offset + signature.magic.size()) {
    return false;
  }

  for (std::size_t i = 0; i < signature.magic.size(); ++i) {
    if ((data[signature.offset + i] ^ xor_key) != signature.magic[i]) {
      return false;
    }
  }

  return true;
}

bool is_candidate_path(const std::filesystem::path& path) {
  const auto extension = path.extension().string();
  return extension == ".dat" || extension == ".thumb" || extension == ".jpg" ||
         extension == ".jpeg" || extension == ".png" || extension == ".gif" ||
         extension == ".webp" || extension == ".bmp" || extension == ".tif" ||
         extension == ".hevc" || extension.empty();
}

class image_output_path {
public:
  static std::filesystem::path for_file(const std::filesystem::path& input_path,
    const std::filesystem::path& output_dir,
    image_format format) {
    return output_dir / (input_path.stem().string() + image_format_extension(format));
  }

  static std::filesystem::path for_relative_file(const std::filesystem::path& input_path,
    const std::filesystem::path& input_root,
    const std::filesystem::path& output_dir,
    image_format format) {
    const auto relative_path = std::filesystem::relative(input_path, input_root);
    const auto output_path = output_dir / relative_path;
    return output_path.parent_path() /
           (output_path.stem().string() + image_format_extension(format));
  }
};

class image_decryptor_engine {
public:
  static std::optional<image_decrypt_result> decrypt_data(
    const std::filesystem::path& encrypted_path,
    const std::filesystem::path& output_path,
    std::vector<std::byte> data,
    const image_decrypt_options& options) {
    image_decrypt_result result {};
    result.input_path = encrypted_path;

    if (!decode_versioned_data(data, result, options)) {
      return std::nullopt;
    }

    normalize_xor_data(data, result);
    if (result.format == image_format::unknown) {
      return std::nullopt;
    }

    result.output_path = output_path.parent_path() /
                         (output_path.stem().string() + image_format_extension(result.format));
    image_file::write(result.output_path, data);
    return result;
  }

  static std::optional<image_decrypt_result> decrypt_to_relative_path(
    const std::filesystem::path& encrypted_path,
    const std::filesystem::path& input_root,
    const std::filesystem::path& output_dir,
    const image_decrypt_options& options) {
    const auto relative_path = std::filesystem::relative(encrypted_path, input_root);
    return decrypt_data(
      encrypted_path, output_dir / relative_path, image_file::read(encrypted_path), options);
  }

  static std::vector<image_decrypt_result> decrypt_directory(
    const std::filesystem::path& input_dir,
    const std::filesystem::path& output_dir,
    const image_decrypt_options& options) {
    std::vector<image_decrypt_result> results;
    if (!std::filesystem::is_directory(input_dir)) {
      return results;
    }

    for (const auto& entry : std::filesystem::recursive_directory_iterator(input_dir)) {
      if (!entry.is_regular_file() || !is_candidate_path(entry.path())) {
        continue;
      }

      auto result = decrypt_to_relative_path(entry.path(), input_dir, output_dir, options);
      if (result) {
        results.push_back(std::move(*result));
      }
    }

    return results;
  }

  static std::optional<image_decrypt_result> decrypt_with_xor(
    const std::filesystem::path& encrypted_path,
    const std::filesystem::path& output_dir,
    std::byte xor_key) {
    auto data = image_file::read(encrypted_path);
    for (auto& byte : data) {
      byte ^= xor_key;
    }

    image_decrypt_result result {};
    result.input_path = encrypted_path;
    result.format = detect_image_format(data);
    result.xor_key = xor_key;
    if (result.format == image_format::unknown) {
      return std::nullopt;
    }

    result.output_path = image_output_path::for_file(encrypted_path, output_dir, result.format);
    image_file::write(result.output_path, data);
    return result;
  }

private:
  static bool decode_versioned_data(std::vector<std::byte>& data,
    image_decrypt_result& result,
    const image_decrypt_options& options) {
    if (has_prefix(data, v1_magic)) {
      data = decrypt_versioned_image_bytes(
        data, std::vector<std::byte>(v1_aes_key.begin(), v1_aes_key.end()), std::byte { 0x88 });
      return true;
    }

    if (!has_prefix(data, v2_magic)) {
      return true;
    }

    if (!options.aes_key) {
      return false;
    }

    data = decrypt_versioned_image_bytes(data, options.aes_key->get(), options.xor_key);
    result.xor_key = options.xor_key;
    return true;
  }

  static void normalize_xor_data(std::vector<std::byte>& data, image_decrypt_result& result) {
    result.format = detect_image_format(data);
    if (result.format != image_format::unknown) {
      return;
    }

    result.xor_key = detect_image_xor_key(data);
    if (!result.xor_key) {
      return;
    }

    for (auto& byte : data) {
      byte ^= *result.xor_key;
    }
    result.format = detect_image_format(data);
  }
};

} // namespace

std::string image_format_extension(image_format format) {
  switch (format) {
  case image_format::jpg:
    return ".jpg";
  case image_format::png:
    return ".png";
  case image_format::gif:
    return ".gif";
  case image_format::webp:
    return ".webp";
  case image_format::bmp:
    return ".bmp";
  case image_format::tif:
    return ".tif";
  case image_format::hevc:
    return ".hevc";
  case image_format::unknown:
  default:
    return "";
  }
}

image_format detect_image_format(const std::vector<std::byte>& data) {
  if (matches_magic(data, jpg_signature)) {
    return image_format::jpg;
  }
  if (matches_magic(data, png_signature)) {
    return image_format::png;
  }
  if (matches_magic(data, gif_signature)) {
    return image_format::gif;
  }
  if (matches_magic(data, webp_riff_signature) && matches_magic(data, webp_marker_signature)) {
    return image_format::webp;
  }
  if (is_valid_bmp_header(data)) {
    return image_format::bmp;
  }
  if (matches_magic(data, tif_le_signature) || matches_magic(data, tif_be_signature)) {
    return image_format::tif;
  }
  if (matches_magic(data, hevc_signature)) {
    return image_format::hevc;
  }

  return image_format::unknown;
}

std::optional<std::byte> detect_image_xor_key(const std::vector<std::byte>& data) {
  for (const auto& signature : signatures) {
    if (data.size() < signature.offset + signature.magic.size() || signature.magic.empty()) {
      continue;
    }

    const auto xor_key = data[signature.offset] ^ signature.magic.front();
    if (signature.format == image_format::webp) {
      const bool riff_matches = matches_xor_magic(data, webp_riff_signature, xor_key);
      const bool webp_matches = matches_xor_magic(data, webp_marker_signature, xor_key);
      if (riff_matches && webp_matches) {
        return xor_key;
      }
      continue;
    }

    if (!matches_xor_magic(data, signature, xor_key)) {
      continue;
    }

    if (signature.format == image_format::bmp &&
        !is_valid_bmp_header(xor_prefix(data, xor_key, bmp_header_probe_size))) {
      continue;
    }

    return xor_key;
  }

  return std::nullopt;
}

std::optional<std::byte> detect_image_xor_key(const std::filesystem::path& encrypted_path) {
  return detect_image_xor_key(image_file(encrypted_path).bytes());
}
bool is_image_v2(const std::filesystem::path& encrypted_path) {
  return image_file(encrypted_path).has_prefix(v2_magic);
}

bool validate_image_v2_key(const std::filesystem::path& encrypted_path,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key) {
  try {
    auto data = image_file::read(encrypted_path);
    if (!has_prefix(data, v2_magic)) {
      return false;
    }

    data = decrypt_versioned_image_bytes(data, aes_key, xor_key);
    return detect_image_format(data) != image_format::unknown;
  }
  catch (...) {
    return false;
  }
}

std::optional<image_decrypt_result> decrypt_image(
  const std::filesystem::path& encrypted_path, const std::filesystem::path& output_dir) {
  return image_decryptor_engine::decrypt_data(encrypted_path,
    output_dir / encrypted_path.filename(),
    image_file::read(encrypted_path),
    {});
}

std::optional<image_decrypt_result> decrypt_image_v2(const std::filesystem::path& encrypted_path,
  const std::filesystem::path& output_dir,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key) {
  const auto data = image_file::read(encrypted_path);
  if (!has_prefix(data, v2_magic)) {
    return std::nullopt;
  }

  return image_decryptor_engine::decrypt_data(
    encrypted_path, output_dir / encrypted_path.filename(), data, { std::cref(aes_key), xor_key });
}

std::optional<image_decrypt_result> decrypt_image(const std::filesystem::path& encrypted_path,
  const std::filesystem::path& output_dir,
  std::byte xor_key) {
  return image_decryptor_engine::decrypt_with_xor(encrypted_path, output_dir, xor_key);
}

std::vector<image_decrypt_result> decrypt_images(
  const std::filesystem::path& input_dir, const std::filesystem::path& output_dir) {
  return image_decryptor_engine::decrypt_directory(input_dir, output_dir, {});
}

std::vector<image_decrypt_result> decrypt_images(const std::filesystem::path& input_dir,
  const std::filesystem::path& output_dir,
  const std::vector<std::byte>& aes_key,
  std::byte xor_key) {
  return image_decryptor_engine::decrypt_directory(input_dir, output_dir, { std::cref(aes_key), xor_key });
}

} // namespace ksana::core
