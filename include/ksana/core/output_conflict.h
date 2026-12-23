#ifndef KSANA_CORE_OUTPUT_CONFLICT_H
#define KSANA_CORE_OUTPUT_CONFLICT_H

#include <stdexcept>

namespace ksana::core {

// Thrown when an output path is already being written by another operation,
// either in this process or in another process. Existing files are left
// unchanged and the caller may retry after the other operation finishes.
class output_conflict : public std::runtime_error {
public:
  output_conflict() : std::runtime_error("output path is in use by another operation") {}
};

} // namespace ksana::core

#endif // KSANA_CORE_OUTPUT_CONFLICT_H
