#pragma once

#include "../../src/core/file_staging.h"

namespace ksana::test {

class temp_directory {
public:
  const std::filesystem::path& path() const noexcept { return owned_.path(); }

private:
  core::detail::owned_directory owned_{std::filesystem::temp_directory_path()};
};

} // namespace ksana::test
