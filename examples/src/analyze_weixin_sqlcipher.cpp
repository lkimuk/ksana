#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct section_info {
  std::string name;
  std::uint32_t virtual_address = 0;
  std::uint32_t virtual_size = 0;
  std::uint32_t raw_pointer = 0;
  std::uint32_t raw_size = 0;
  std::uint32_t characteristics = 0;
};

struct pe_image {
  std::vector<std::byte> bytes;
  std::uint64_t image_base = 0;
  std::vector<section_info> sections;
};

struct string_hit {
  std::string pattern;
  std::uint32_t rva = 0;
  std::uint32_t file_offset = 0;
  std::string section;
};

struct xref_hit {
  std::uint32_t from_rva = 0;
  std::uint32_t target_rva = 0;
  std::string section;
  std::string kind;
};

struct call_hit {
  std::uint32_t from_rva = 0;
  std::uint32_t target_rva = 0;
};

template<typename T>
T read_le(std::span<const std::byte> bytes, std::size_t offset) {
  if (offset + sizeof(T) > bytes.size()) {
    throw std::runtime_error("truncated pe image");
  }

  T value {};
  for (std::size_t i = 0; i < sizeof(T); ++i) {
    value |= static_cast<T>(std::to_integer<unsigned char>(bytes[offset + i])) << (i * 8);
  }
  return value;
}

std::vector<std::byte> read_file(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open " + path.string());
  }

  input.seekg(0, std::ios::end);
  const auto size = input.tellg();
  input.seekg(0, std::ios::beg);

  std::vector<std::byte> bytes(static_cast<std::size_t>(size));
  input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (!input) {
    throw std::runtime_error("failed to read " + path.string());
  }

  return bytes;
}

std::string section_name(std::span<const std::byte> bytes, std::size_t offset) {
  std::string result;
  for (std::size_t i = 0; i < 8 && offset + i < bytes.size(); ++i) {
    const auto ch = std::to_integer<unsigned char>(bytes[offset + i]);
    if (ch == 0) {
      break;
    }
    result.push_back(static_cast<char>(ch));
  }
  return result;
}

pe_image load_pe(const std::filesystem::path& path) {
  pe_image image;
  image.bytes = read_file(path);
  const std::span<const std::byte> bytes(image.bytes.data(), image.bytes.size());

  if (read_le<std::uint16_t>(bytes, 0) != 0x5a4d) {
    throw std::runtime_error("not an mz image");
  }

  const auto pe_offset = read_le<std::uint32_t>(bytes, 0x3c);
  if (read_le<std::uint32_t>(bytes, pe_offset) != 0x00004550) {
    throw std::runtime_error("not a pe image");
  }

  const auto coff_offset = pe_offset + 4;
  const auto section_count = read_le<std::uint16_t>(bytes, coff_offset + 2);
  const auto optional_size = read_le<std::uint16_t>(bytes, coff_offset + 16);
  const auto optional_offset = coff_offset + 20;
  const auto magic = read_le<std::uint16_t>(bytes, optional_offset);
  if (magic == 0x20b) {
    image.image_base = read_le<std::uint64_t>(bytes, optional_offset + 24);
  } else if (magic == 0x10b) {
    image.image_base = read_le<std::uint32_t>(bytes, optional_offset + 28);
  } else {
    throw std::runtime_error("unsupported optional header");
  }

  const auto section_offset = optional_offset + optional_size;
  for (std::uint16_t i = 0; i < section_count; ++i) {
    const auto offset = section_offset + static_cast<std::uint32_t>(i) * 40;
    image.sections.push_back(section_info {
      section_name(bytes, offset),
      read_le<std::uint32_t>(bytes, offset + 12),
      read_le<std::uint32_t>(bytes, offset + 8),
      read_le<std::uint32_t>(bytes, offset + 20),
      read_le<std::uint32_t>(bytes, offset + 16),
      read_le<std::uint32_t>(bytes, offset + 36),
    });
  }

  return image;
}

bool is_executable(const section_info& section) {
  return (section.characteristics & 0x20000000u) != 0;
}

bool is_readable_data(const section_info& section) {
  return !is_executable(section) && (section.characteristics & 0x40000000u) != 0;
}

std::optional<std::uint32_t> file_offset_to_rva(const pe_image& image, std::uint32_t file_offset) {
  for (const auto& section : image.sections) {
    const auto begin = section.raw_pointer;
    const auto end = section.raw_pointer + std::max(section.raw_size, section.virtual_size);
    if (file_offset >= begin && file_offset < end) {
      return section.virtual_address + (file_offset - section.raw_pointer);
    }
  }
  return std::nullopt;
}

std::optional<std::uint32_t> rva_to_file_offset(const pe_image& image, std::uint32_t rva) {
  for (const auto& section : image.sections) {
    const auto begin = section.virtual_address;
    const auto end = section.virtual_address + std::max(section.raw_size, section.virtual_size);
    if (rva >= begin && rva < end) {
      return section.raw_pointer + (rva - section.virtual_address);
    }
  }
  return std::nullopt;
}

std::string section_for_rva(const pe_image& image, std::uint32_t rva) {
  for (const auto& section : image.sections) {
    const auto begin = section.virtual_address;
    const auto end = section.virtual_address + std::max(section.raw_size, section.virtual_size);
    if (rva >= begin && rva < end) {
      return section.name;
    }
  }
  return {};
}

std::vector<string_hit> find_strings(const pe_image& image, const std::vector<std::string>& patterns) {
  std::vector<string_hit> hits;
  const auto* begin = reinterpret_cast<const char*>(image.bytes.data());
  const auto* end = begin + image.bytes.size();

  for (const auto& pattern : patterns) {
    const auto* cursor = begin;
    while (cursor < end) {
      cursor = std::search(cursor, end, pattern.begin(), pattern.end());
      if (cursor == end) {
        break;
      }

      const auto file_offset = static_cast<std::uint32_t>(cursor - begin);
      if (const auto rva = file_offset_to_rva(image, file_offset)) {
        hits.push_back(string_hit {
          pattern,
          *rva,
          file_offset,
          section_for_rva(image, *rva),
        });
      }
      ++cursor;
    }
  }

  std::sort(hits.begin(), hits.end(), [](const auto& lhs, const auto& rhs) {
    if (lhs.rva != rhs.rva) {
      return lhs.rva < rhs.rva;
    }
    return lhs.pattern < rhs.pattern;
  });
  return hits;
}

std::int32_t signed_disp32(std::span<const std::byte> bytes, std::size_t offset) {
  return static_cast<std::int32_t>(read_le<std::uint32_t>(bytes, offset));
}

bool looks_like_rip_relative(std::span<const std::byte> bytes, std::size_t i, std::size_t& length) {
  const auto b0 = std::to_integer<unsigned int>(bytes[i]);
  const auto b1 = i + 1 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 1]) : 0;
  const auto b2 = i + 2 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 2]) : 0;

  if ((b0 == 0x48 || b0 == 0x4c) && (b1 == 0x8d || b1 == 0x8b) && (b2 & 0xc7) == 0x05) {
    length = 7;
    return true;
  }

  if ((b0 == 0x8d || b0 == 0x8b) && (b1 & 0xc7) == 0x05) {
    length = 6;
    return true;
  }

  return false;
}

std::vector<xref_hit> find_xrefs(const pe_image& image, const std::set<std::uint32_t>& targets) {
  std::vector<xref_hit> hits;
  const std::span<const std::byte> bytes(image.bytes.data(), image.bytes.size());

  for (const auto& section : image.sections) {
    if (!is_executable(section) || section.raw_pointer >= image.bytes.size()) {
      continue;
    }

    const auto raw_end = std::min<std::size_t>(
      image.bytes.size(), static_cast<std::size_t>(section.raw_pointer) + section.raw_size);

    for (std::size_t file_i = section.raw_pointer; file_i + 8 < raw_end; ++file_i) {
      const auto insn_rva =
        section.virtual_address + static_cast<std::uint32_t>(file_i - section.raw_pointer);
      std::size_t length = 0;
      if (looks_like_rip_relative(bytes, file_i, length)) {
        const auto disp_offset = file_i + length - 4;
        const auto target = static_cast<std::uint32_t>(
          static_cast<std::int64_t>(insn_rva + length) + signed_disp32(bytes, disp_offset));
        if (targets.find(target) != targets.end()) {
          hits.push_back(xref_hit { insn_rva, target, section.name, "rip-rel" });
        }
      }

      const auto imm = read_le<std::uint32_t>(bytes, file_i);
      if (targets.find(imm) != targets.end()) {
        hits.push_back(xref_hit { insn_rva, imm, section.name, "imm32-rva" });
      }

      const auto abs64 = read_le<std::uint64_t>(bytes, file_i);
      if (abs64 >= image.image_base) {
        const auto rva = static_cast<std::uint32_t>(abs64 - image.image_base);
        if (targets.find(rva) != targets.end()) {
          hits.push_back(xref_hit { insn_rva, rva, section.name, "imm64-va" });
        }
      }
    }
  }

  std::sort(hits.begin(), hits.end(), [](const auto& lhs, const auto& rhs) {
    if (lhs.from_rva != rhs.from_rva) {
      return lhs.from_rva < rhs.from_rva;
    }
    return lhs.target_rva < rhs.target_rva;
  });
  return hits;
}

std::vector<xref_hit> find_data_references(
  const pe_image& image, const std::set<std::uint32_t>& targets) {
  std::vector<xref_hit> hits;
  const std::span<const std::byte> bytes(image.bytes.data(), image.bytes.size());
  for (const auto& section : image.sections) {
    if (!is_readable_data(section) || section.raw_pointer >= image.bytes.size()) {
      continue;
    }
    const auto raw_end = std::min<std::size_t>(
      image.bytes.size(), static_cast<std::size_t>(section.raw_pointer) + section.raw_size);
    for (std::size_t file_i = section.raw_pointer; file_i + 4 <= raw_end; ++file_i) {
      const auto from = section.virtual_address +
                        static_cast<std::uint32_t>(file_i - section.raw_pointer);
      const auto relative = read_le<std::uint32_t>(bytes, file_i);
      if (targets.contains(relative)) {
        hits.push_back({from, relative, section.name, "data-rva32"});
      }
      if (file_i + 8 > raw_end) {
        continue;
      }
      const auto absolute = read_le<std::uint64_t>(bytes, file_i);
      if (absolute < image.image_base) {
        continue;
      }
      const auto rva64 = absolute - image.image_base;
      if (rva64 > std::numeric_limits<std::uint32_t>::max()) {
        continue;
      }
      const auto target = static_cast<std::uint32_t>(rva64);
      if (!targets.contains(target)) {
        continue;
      }
      hits.push_back({from, target, section.name, "data-va"});
    }
  }
  return hits;
}

std::vector<call_hit> find_direct_calls(
  const pe_image& image, std::uint32_t start_rva, std::uint32_t byte_count) {
  std::vector<call_hit> calls;
  const auto start_file = rva_to_file_offset(image, start_rva);
  if (!start_file) {
    return calls;
  }

  const auto section_name = section_for_rva(image, start_rva);
  auto section_it = std::find_if(image.sections.begin(), image.sections.end(), [&](const auto& section) {
    return section.name == section_name;
  });
  if (section_it == image.sections.end()) {
    return calls;
  }

  const auto section_end =
    static_cast<std::size_t>(section_it->raw_pointer) + static_cast<std::size_t>(section_it->raw_size);
  const auto end_file =
    std::min<std::size_t>(image.bytes.size(), std::min<std::size_t>(section_end, *start_file + byte_count));
  const std::span<const std::byte> bytes(image.bytes.data(), image.bytes.size());

  for (std::size_t file_i = *start_file; file_i + 5 <= end_file; ++file_i) {
    if (std::to_integer<unsigned int>(bytes[file_i]) != 0xe8) {
      continue;
    }

    const auto insn_rva = start_rva + static_cast<std::uint32_t>(file_i - *start_file);
    const auto target = static_cast<std::uint32_t>(
      static_cast<std::int64_t>(insn_rva + 5) + signed_disp32(bytes, file_i + 1));
    calls.push_back(call_hit { insn_rva, target });
  }

  return calls;
}

std::optional<std::uint32_t> find_function_start(const pe_image& image, std::uint32_t rva) {
  const auto file_offset = rva_to_file_offset(image, rva);
  if (!file_offset) {
    return std::nullopt;
  }

  const auto section_name = section_for_rva(image, rva);
  auto section_it = std::find_if(image.sections.begin(), image.sections.end(), [&](const auto& section) {
    return section.name == section_name;
  });
  if (section_it == image.sections.end()) {
    return std::nullopt;
  }

  const auto section_file_begin = static_cast<std::size_t>(section_it->raw_pointer);
  const auto begin = *file_offset > 512 ? *file_offset - 512 : section_file_begin;
  const auto scan_begin = std::max<std::size_t>(begin, section_file_begin);

  for (std::size_t i = *file_offset; i-- > scan_begin;) {
    const auto b0 = std::to_integer<unsigned int>(image.bytes[i]);
    const auto b1 = i + 1 < image.bytes.size() ? std::to_integer<unsigned int>(image.bytes[i + 1]) : 0;
    const auto b2 = i + 2 < image.bytes.size() ? std::to_integer<unsigned int>(image.bytes[i + 2]) : 0;
    const auto b3 = i + 3 < image.bytes.size() ? std::to_integer<unsigned int>(image.bytes[i + 3]) : 0;

    const bool common_x64_prologue =
      (b0 == 0x40 && b1 == 0x53) || (b0 == 0x48 && b1 == 0x89 && b2 == 0x5c) ||
      (b0 == 0x48 && b1 == 0x83 && b2 == 0xec) || (b0 == 0x48 && b1 == 0x81 && b2 == 0xec) ||
      (b0 == 0x41 && b1 == 0x56) || (b0 == 0x48 && b1 == 0x8b && b2 == 0xc4) ||
      (b0 == 0x4c && b1 == 0x8b && b2 == 0xdc) ||
      (b0 == 0xcc && b1 == 0xcc && b2 != 0xcc && b3 != 0xcc);
    if (common_x64_prologue) {
      const auto section_delta = static_cast<std::uint32_t>(i - section_it->raw_pointer);
      return section_it->virtual_address + section_delta;
    }
  }

  return std::nullopt;
}

std::string hex64(std::uint64_t value) {
  std::ostringstream out;
  out << "0x" << std::hex << std::nouppercase << value;
  return out.str();
}

void print_sections(const pe_image& image) {
  std::cout << "sections\n";
  for (const auto& section : image.sections) {
    std::cout << "  " << std::setw(8) << std::left << section.name << " rva="
              << hex64(section.virtual_address) << " raw=" << hex64(section.raw_pointer)
              << " size=" << hex64(section.raw_size)
              << (is_executable(section) ? " exec" : "")
              << (is_readable_data(section) ? " data" : "") << '\n';
  }
}

void print_hits(const pe_image& image, const std::vector<string_hit>& strings) {
  std::map<std::string, std::vector<string_hit>> by_pattern;
  for (const auto& hit : strings) {
    by_pattern[hit.pattern].push_back(hit);
  }

  std::cout << "\nstring hits\n";
  for (const auto& [pattern, hits] : by_pattern) {
    std::cout << "  " << std::quoted(pattern) << ": " << hits.size() << '\n';
    for (const auto& hit : hits) {
      std::cout << "    rva=" << hex64(hit.rva) << " file=" << hex64(hit.file_offset)
                << " section=" << hit.section
                << " va=" << hex64(image.image_base + hit.rva) << '\n';
    }
  }
}

void print_xrefs(const pe_image& image,
  const std::vector<string_hit>& strings,
  const std::vector<xref_hit>& xrefs) {
  std::map<std::uint32_t, std::string> target_names;
  for (const auto& hit : strings) {
    target_names.emplace(hit.rva, hit.pattern);
  }

  std::map<std::uint32_t, std::vector<xref_hit>> by_function;
  for (const auto& xref : xrefs) {
    const auto function_start = find_function_start(image, xref.from_rva).value_or(xref.from_rva);
    by_function[function_start].push_back(xref);
  }

  std::cout << "\nxrefs grouped by nearby function start\n";
  for (const auto& [function_rva, hits] : by_function) {
    std::cout << "  function " << hex64(function_rva) << " va="
              << hex64(image.image_base + function_rva) << " refs=" << hits.size() << '\n';
    for (const auto& hit : hits) {
      std::cout << "    " << hit.kind << " at " << hex64(hit.from_rva) << " -> "
                << hex64(hit.target_rva) << " " << std::quoted(target_names[hit.target_rva])
                << '\n';
    }

    const auto calls = find_direct_calls(image, function_rva, 0x300);
    if (!calls.empty()) {
      std::cout << "    direct calls in first 0x300 bytes:";
      for (const auto& call : calls) {
        std::cout << ' ' << hex64(call.from_rva) << "->" << hex64(call.target_rva);
      }
      std::cout << '\n';
    }
  }
}

void print_data_references(
  const std::vector<string_hit>& strings, const std::vector<xref_hit>& references) {
  std::map<std::uint32_t, std::string> names;
  for (const auto& hit : strings) {
    names.emplace(hit.rva, hit.pattern);
  }
  std::cout << "\ndata references to strings\n";
  if (references.empty()) {
    std::cout << "  none\n";
    return;
  }
  for (const auto& reference : references) {
    std::cout << "  at " << hex64(reference.from_rva) << " section=" << reference.section
              << " -> " << hex64(reference.target_rva) << ' '
              << std::quoted(names[reference.target_rva]) << '\n';
  }
}

std::vector<int> parse_version_parts(const std::string& text) {
  std::vector<int> parts;
  std::size_t start = 0;
  while (start <= text.size()) {
    const auto dot = text.find('.', start);
    const auto piece = text.substr(start, dot == std::string::npos ? std::string::npos : dot - start);
    if (piece.empty() || !std::all_of(piece.begin(), piece.end(), [](unsigned char ch) {
          return std::isdigit(ch) != 0;
        })) {
      return {};
    }
    parts.push_back(std::stoi(piece));
    if (dot == std::string::npos) {
      break;
    }
    start = dot + 1;
  }
  return parts;
}

// Installed layout is <root>/<version>/Weixin.dll; pick the newest version directory.
std::filesystem::path default_weixin_dll() {
  std::vector<std::pair<std::vector<int>, std::filesystem::path>> versioned;
  for (const auto& root : { std::filesystem::path("D:/Weixin"),
         std::filesystem::path("C:/Program Files/Tencent/Weixin") }) {
    std::error_code error;
    const auto end = std::filesystem::directory_iterator();
    for (auto it = std::filesystem::directory_iterator(root, error); !error && it != end;
         it.increment(error)) {
      const auto dll = it->path() / "Weixin.dll";
      std::error_code exists_error;
      if (!std::filesystem::exists(dll, exists_error)) {
        continue;
      }
      const auto parts = parse_version_parts(it->path().filename().string());
      if (!parts.empty()) {
        versioned.emplace_back(parts, dll);
      }
    }
  }
  if (!versioned.empty()) {
    return std::max_element(versioned.begin(),
      versioned.end(),
      [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; })->second;
  }

  const std::array<std::filesystem::path, 2> fallback_paths {
    std::filesystem::path("D:/Weixin/Weixin.dll"),
    std::filesystem::path("C:/Program Files/Tencent/Weixin/Weixin.dll"),
  };
  for (const auto& path : fallback_paths) {
    if (std::filesystem::exists(path)) {
      return path;
    }
  }
  return fallback_paths.front();
}

constexpr std::array<std::uint8_t, 32> known_codec_key_mask {
  0x55, 0xe8, 0x9c, 0x9f, 0xcc, 0x23, 0xe3, 0x28,
  0x3f, 0x46, 0x54, 0xd4, 0xf9, 0xd7, 0x23, 0x7e,
  0x4a, 0xcc, 0x82, 0xe5, 0xca, 0xd1, 0x41, 0x2c,
  0x5f, 0xc6, 0x59, 0xcb, 0x2a, 0x33, 0xad, 0xaf,
};

constexpr std::array<std::uint8_t, 32> known_config_cipher_mask {
  0xd2, 0xc7, 0x44, 0x24, 0x58, 0x02, 0x00, 0x00,
  0x00, 0x48, 0x89, 0x44, 0x24, 0x50, 0x48, 0x8b,
  0x45, 0x00, 0x48, 0x84, 0x4c, 0x24, 0x48, 0x48,
  0x89, 0x44, 0x25, 0x40, 0x48, 0x58, 0x4c, 0x24,
};

struct data_ref {
  std::uint32_t from_rva = 0;
  std::uint32_t target_rva = 0;
};

// 16-byte SIMD loads/XORs with a RIP-relative memory operand.
std::vector<std::size_t> simd_operand_offsets(std::span<const std::byte> bytes, std::size_t i) {
  std::vector<std::size_t> modrm_offsets;
  const auto b0 = std::to_integer<unsigned int>(bytes[i]);
  const auto b1 = i + 1 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 1]) : 0;
  const auto b2 = i + 2 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 2]) : 0;
  const auto b3 = i + 3 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 3]) : 0;
  const auto b4 = i + 4 < bytes.size() ? std::to_integer<unsigned int>(bytes[i + 4]) : 0;

  // Legacy SSE: [66|F2|F3|none] 0F opcode modrm
  const bool legacy_prefix = b0 == 0x66 || b0 == 0xf2 || b0 == 0xf3;
  if (legacy_prefix && b1 == 0x0f) {
    const auto opcode = b2;
    const bool is_16byte = opcode == 0x6f || opcode == 0x7f || opcode == 0x10 || opcode == 0x11 ||
                            opcode == 0x28 || opcode == 0x29 || opcode == 0x57 || opcode == 0xef ||
                            opcode == 0x6e || opcode == 0x7e;
    if (is_16byte && (b3 & 0xc7) == 0x05) {
      modrm_offsets.push_back(i + 3);
    }
    return modrm_offsets;
  }
  if (b0 == 0x0f) {
    const auto opcode = b1;
    const bool is_16byte = opcode == 0x6f || opcode == 0x7f || opcode == 0x10 || opcode == 0x11 ||
                            opcode == 0x28 || opcode == 0x29 || opcode == 0x57;
    if (is_16byte && (b2 & 0xc7) == 0x05) {
      modrm_offsets.push_back(i + 2);
    }
    return modrm_offsets;
  }
  // 2-byte VEX (C5).
  if (b0 == 0xc5 && (b3 & 0xc7) == 0x05) {
    modrm_offsets.push_back(i + 3);
    return modrm_offsets;
  }
  // 3-byte VEX (C4).
  if (b0 == 0xc4 && (b4 & 0xc7) == 0x05) {
    modrm_offsets.push_back(i + 4);
    return modrm_offsets;
  }
  return modrm_offsets;
}

std::vector<data_ref> collect_simd_data_refs(const pe_image& image) {
  std::vector<data_ref> refs;
  const std::span<const std::byte> bytes(image.bytes.data(), image.bytes.size());
  for (const auto& section : image.sections) {
    if (!is_executable(section) || section.raw_pointer >= image.bytes.size()) {
      continue;
    }
    const auto raw_end = std::min<std::size_t>(
      image.bytes.size(), static_cast<std::size_t>(section.raw_pointer) + section.raw_size);
    for (std::size_t file_i = section.raw_pointer; file_i + 8 < raw_end; ++file_i) {
      for (const auto modrm_offset : simd_operand_offsets(bytes, file_i)) {
        const auto disp_offset = modrm_offset + 1;
        if (disp_offset + 4 > raw_end) {
          continue;
        }
        const auto next_rva = section.virtual_address +
                              static_cast<std::uint32_t>(disp_offset + 4 - section.raw_pointer);
        const auto target = static_cast<std::int64_t>(next_rva) + signed_disp32(bytes, disp_offset);
        if (target <= 0 || target > std::numeric_limits<std::uint32_t>::max()) {
          continue;
        }
        const auto target_rva = static_cast<std::uint32_t>(target);
        const auto target_section = section_for_rva(image, target_rva);
        if (target_section.empty()) {
          continue;
        }
        const auto file_offset = rva_to_file_offset(image, target_rva);
        if (!file_offset || *file_offset + 16 > image.bytes.size()) {
          continue;
        }
        refs.push_back({ section.virtual_address +
                           static_cast<std::uint32_t>(file_i - section.raw_pointer),
          target_rva });
      }
    }
  }
  return refs;
}

void print_mask_scan(const pe_image& image) {
  std::cout << "\nknown mask scan\n";
  auto scan_known = [&](const char* label, const auto& known_mask) {
    const auto* begin = reinterpret_cast<const char*>(image.bytes.data());
    const auto* end = begin + image.bytes.size();
    const auto needle = reinterpret_cast<const char*>(known_mask.data());
    bool any = false;
    for (auto cursor = begin;;) {
      cursor = std::search(cursor, end, needle, needle + known_mask.size());
      if (cursor == end) {
        break;
      }
      const auto file_offset = static_cast<std::uint32_t>(cursor - begin);
      const auto rva = file_offset_to_rva(image, file_offset).value_or(0);
      std::cout << "  " << label << " at file=" << hex64(file_offset) << " rva=" << hex64(rva)
                << " section=" << section_for_rva(image, rva) << '\n';
      any = true;
      cursor += known_mask.size();
    }
    if (!any) {
      std::cout << "  " << label << " not found\n";
    }
  };
  scan_known("codec mask (4.1.10.53)", known_codec_key_mask);
  scan_known("config-cipher mask (4.1.10+ / 4.2.0.53)", known_config_cipher_mask);

  const auto refs = collect_simd_data_refs(image);
  std::cout << "\nsimd data refs: " << refs.size() << '\n';
  std::map<std::uint32_t, std::vector<std::uint32_t>> refs_by_target;
  for (const auto& ref : refs) {
    refs_by_target[ref.target_rva].push_back(ref.from_rva);
  }

  std::cout << "\n32-byte constant pairs (two nearby refs to adjacent 16-byte data blocks)\n";
  std::set<std::uint32_t> reported;
  std::size_t candidates = 0;
  for (const auto& [target, froms] : refs_by_target) {
    if (target % 16 != 0 || reported.contains(target)) {
      continue;
    }
    const auto upper = refs_by_target.find(target + 16);
    if (upper == refs_by_target.end()) {
      continue;
    }
    bool nearby = false;
    for (const auto lower_from : froms) {
      for (const auto upper_from : upper->second) {
        const auto distance = lower_from > upper_from ? lower_from - upper_from : upper_from - lower_from;
        if (distance <= 256) {
          nearby = true;
          break;
        }
      }
      if (nearby) break;
    }
    if (!nearby) continue;
    reported.insert(target);
    ++candidates;
    std::ostringstream hex;
    const auto file_offset = rva_to_file_offset(image, target);
    if (!file_offset) continue;
    hex << std::hex << std::setfill('0');
    for (std::size_t k = 0; k < 32; ++k) {
      hex << std::setw(2) << std::to_integer<unsigned int>(image.bytes[*file_offset + k]);
    }
    std::cout << "  rva=" << hex64(target) << " from=(";
    for (std::size_t k = 0; k < froms.size(); ++k) {
      std::cout << (k ? "," : "") << hex64(froms[k]);
    }
    std::cout << ") hex=" << hex.str() << '\n';
  }
  std::cout << "  candidates: " << candidates << '\n';
}

std::vector<std::string> sqlcipher_patterns() {
  return {
    "PRAGMA cipher_",
    "PRAGMA kdf_iter",
    "PRAGMA cipher_page_size = %d;",
    "PRAGMA cipher_use_hmac = %d;",
    "PRAGMA cipher_hmac_algorithm = %s;",
    "PRAGMA cipher_kdf_algorithm = %s;",
    "PRAGMA cipher is no longer supported.",
    "PRAGMA rekey_cipher is no longer supported.",
    "HMAC_SHA512",
    "PBKDF2_HMAC_SHA512",
    "SQLite format 3",
    "cipher_page_size",
    "cipher_hmac_algorithm",
    "cipher_kdf_algorithm",
  };
}

std::vector<std::string> message_bridge_patterns() {
  return {
    "sendmsg_forward",
    "SendMsgFailed",
    "onMsgNew",
    "g.AddMsg",
    "message_id",
    "message_local_id",
    "message_svr_id",
    "sender_id",
    "message_create_time",
    "message_local_type",
  };
}

} // namespace

int main(int argc, char** argv) try {
  auto dll_path = default_weixin_dll();
  auto patterns = sqlcipher_patterns();
  bool mask_scan = false;
  bool path_set = false;
  for (int index = 1; index < argc; ++index) {
    const std::string_view arg(argv[index]);
    if (arg == "--bridge") {
      patterns = message_bridge_patterns();
    } else if (arg == "--mask") {
      mask_scan = true;
    } else if (arg == "--pattern") {
      if (++index >= argc) {
        throw std::invalid_argument("--pattern requires a value");
      }
      if (patterns == sqlcipher_patterns() || patterns == message_bridge_patterns()) {
        patterns.clear();
      }
      patterns.emplace_back(argv[index]);
    } else if (arg.starts_with('-')) {
      throw std::invalid_argument("unknown option: " + std::string(arg));
    } else if (!path_set) {
      dll_path = std::filesystem::path(argv[index]);
      path_set = true;
    } else {
      throw std::invalid_argument("only one Weixin.dll path may be specified");
    }
  }
  if (patterns.empty()) {
    throw std::invalid_argument("at least one analysis pattern is required");
  }
  std::cout << "image: " << dll_path.string() << '\n';

  const auto image = load_pe(dll_path);
  std::cout << "image base: " << hex64(image.image_base) << '\n';
  std::cout << "file bytes: " << image.bytes.size() << '\n';
  print_sections(image);

  if (mask_scan) {
    print_mask_scan(image);
    return 0;
  }

  const auto strings = find_strings(image, patterns);
  print_hits(image, strings);

  std::set<std::uint32_t> targets;
  for (const auto& hit : strings) {
    targets.insert(hit.rva);
  }

  const auto xrefs = find_xrefs(image, targets);
  print_xrefs(image, strings, xrefs);

  const auto data_references = find_data_references(image, targets);
  print_data_references(strings, data_references);
  if (!data_references.empty()) {
    std::map<std::uint32_t, std::string> names;
    for (const auto& hit : strings) {
      names.emplace(hit.rva, hit.pattern);
    }
    std::set<std::uint32_t> pointer_targets;
    std::vector<string_hit> pointer_labels;
    for (const auto& reference : data_references) {
      if (!pointer_targets.insert(reference.from_rva).second) {
        continue;
      }
      pointer_labels.push_back({
        .pattern = "data->" + names[reference.target_rva],
        .rva = reference.from_rva,
        .file_offset = rva_to_file_offset(image, reference.from_rva).value_or(0),
        .section = reference.section,
      });
    }
    const auto indirect_xrefs = find_xrefs(image, pointer_targets);
    std::cout << "\ncode references to string-pointer slots\n";
    print_xrefs(image, pointer_labels, indirect_xrefs);
  }

  if (xrefs.empty()) {
    std::cout << "\nno direct xrefs found; next step is pattern-matching sqlcipher code paths\n";
  } else {
    std::cout << "\nsummary: " << strings.size() << " strings, " << xrefs.size()
              << " direct xrefs\n";
  }

  return 0;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}
