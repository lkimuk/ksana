#ifndef KSANA_SRC_PLATFORM_PROCESS_MEMORY_H
#define KSANA_SRC_PLATFORM_PROCESS_MEMORY_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ksana::platform {

struct process_info {
  std::uint32_t process_id = 0;
  std::string image_name;
  std::uint64_t memory_kb = 0;
};

struct memory_region {
  std::uintptr_t base_address = 0;
  std::size_t size = 0;
};

std::vector<process_info> find_processes_by_names(const std::vector<std::string>& image_names);
bool process_has_module(std::uint32_t process_id, const std::string& module_name);
std::vector<memory_region> list_readable_memory_regions(std::uint32_t process_id);
std::vector<std::byte> read_process_memory(
  std::uint32_t process_id, std::uintptr_t address, std::size_t size);

} // namespace ksana::platform

#endif // KSANA_SRC_PLATFORM_PROCESS_MEMORY_H
