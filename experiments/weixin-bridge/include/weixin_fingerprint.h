#ifndef KSANA_EXPERIMENTAL_WEIXIN_FINGERPRINT_H
#define KSANA_EXPERIMENTAL_WEIXIN_FINGERPRINT_H

#include <string>

namespace ksana::bridge {

inline constexpr char supported_profile_id[] =
  "weixin-4.1.10.53-ab35cfbd7aa9514e";
inline constexpr char supported_weixin_sha256[] =
  "ab35cfbd7aa9514ec0530747cfc59cae9deb0dd46d953548d3cf01919c62a577";

struct weixin_fingerprint {
  std::string profile_id = supported_profile_id;
  std::string module_path;
  std::string file_version;
  std::string sha256;
  bool match = false;
  std::string detail;
};

weixin_fingerprint inspect_loaded_weixin();

} // namespace ksana::bridge

#endif
