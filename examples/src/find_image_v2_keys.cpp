#include <ksana/ksana.h>

#include <filesystem>
#include <format>
#include <iostream>
#include <vector>

namespace {

std::string key_to_hex(const std::vector<std::byte>& key) {
  std::string output;
  output.reserve(key.size() * 2);
  for (const auto byte : key) {
    output += std::format("{:02x}", std::to_integer<unsigned int>(byte));
  }
  return output;
}

} // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: find_image_v2_keys <v2-image-file-or-directory> [pid ...]\n";
    return 2;
  }

  const std::filesystem::path input(argv[1]);
  const auto candidates = std::filesystem::is_directory(input)
                            ? ksana::core::find_image_v2_keys_for_directory(input)
                            : ksana::core::find_image_v2_keys_for_images({input});
  std::cout << "verified image v2 keys: " << candidates.size() << '\n';
  for (const auto& candidate : candidates) {
    std::cout << "  pid=" << candidate.process_id << " address=0x" << std::hex << candidate.address
              << std::dec << " key_hex=" << key_to_hex(candidate.aes_key)
              << " source_hex=" << candidate.source_hex << '\n';
  }

  return candidates.empty() ? 1 : 0;
}
