#include <ksana/ksana.h>

#include "example_support.h"

#include <filesystem>
#include <iostream>
#include <optional>
#include <vector>

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: verify_images <image-file-or-directory> [output-dir] [v2-aes-key]\n";
    return 2;
  }

  const std::filesystem::path input_path(argv[1]);
  const std::filesystem::path output_dir =
    argc >= 3 ? std::filesystem::path(argv[2])
              : std::filesystem::current_path() / "build" / "image_verify_output";
  std::optional<std::vector<std::byte>> aes_key;
  if (argc >= 4) {
    aes_key = ksana::examples::aes_key_parser::parse(argv[3]);
    if (!aes_key) {
      std::cerr << "invalid v2 aes key: expected 16 ascii chars or 32 hex chars\n";
      return 2;
    }
  }

  if (std::filesystem::is_regular_file(input_path)) {
    auto result = aes_key ? ksana::core::decrypt_image_v2(input_path, output_dir, *aes_key)
                          : ksana::core::decrypt_image(input_path, output_dir);
    if (!result) {
      std::cerr << "unsupported image: " << input_path.string() << '\n';
      return 1;
    }

    std::cout << "decoded " << result->input_path.string() << " -> " << result->output_path.string()
              << '\n';
    return 0;
  }

  const auto results = aes_key ? ksana::core::decrypt_images(input_path, output_dir, *aes_key)
                               : ksana::core::decrypt_images(input_path, output_dir);
  std::cout << "decoded images: " << results.size() << '\n';
  for (const auto& result : results) {
    std::cout << "  " << std::filesystem::relative(result.input_path, input_path).string() << " -> "
              << std::filesystem::relative(result.output_path, output_dir).string() << '\n';
  }

  return results.empty() ? 1 : 0;
}
