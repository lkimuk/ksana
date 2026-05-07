#include <ksana/ksana.h>

#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
  if (argc < 3) {
    std::cerr << "usage: verify_image_resources <attach-root> <image-md5> [username]\n";
    return 2;
  }

  const std::filesystem::path attach_root(argv[1]);
  const std::string image_md5(argv[2]);
  std::vector<ksana::core::image_resource_candidate> candidates;
  if (argc >= 4) {
    candidates = ksana::core::find_image_resources(attach_root, argv[3], image_md5);
  }
  else {
    candidates = ksana::core::find_image_resources(attach_root, image_md5);
  }

  std::cout << "candidates: " << candidates.size() << '\n';
  for (const auto& candidate : candidates) {
    std::cout << "  " << std::filesystem::relative(candidate.path, attach_root).string()
              << " size=" << candidate.size << " quality=" << static_cast<int>(candidate.quality)
              << '\n';
  }

  const auto preferred = ksana::core::select_preferred_image_resource(candidates);
  if (preferred) {
    std::cout << "preferred: " << std::filesystem::relative(preferred->path, attach_root).string()
              << '\n';
  }

  return candidates.empty() ? 1 : 0;
}
