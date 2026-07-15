#include "weixin_fingerprint.h"

#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace ksana::bridge {
namespace {

class algorithm_handle {
public:
  ~algorithm_handle() {
    if (value_ != nullptr) {
      BCryptCloseAlgorithmProvider(value_, 0);
    }
  }
  BCRYPT_ALG_HANDLE* out() noexcept { return &value_; }
  BCRYPT_ALG_HANDLE get() const noexcept { return value_; }

private:
  BCRYPT_ALG_HANDLE value_ = nullptr;
};

class hash_handle {
public:
  ~hash_handle() {
    if (value_ != nullptr) {
      BCryptDestroyHash(value_);
    }
  }
  BCRYPT_HASH_HANDLE* out() noexcept { return &value_; }
  BCRYPT_HASH_HANDLE get() const noexcept { return value_; }

private:
  BCRYPT_HASH_HANDLE value_ = nullptr;
};

std::string wide_to_utf8(std::wstring_view value) {
  if (value.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    nullptr,
    0,
    nullptr,
    nullptr);
  if (size <= 0) {
    throw std::runtime_error("failed to convert module path to UTF-8");
  }
  std::string result(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8,
    WC_ERR_INVALID_CHARS,
    value.data(),
    static_cast<int>(value.size()),
    result.data(),
    size,
    nullptr,
    nullptr);
  return result;
}

std::wstring module_path(HMODULE module) {
  std::wstring path(32768, L'\0');
  const DWORD length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
  if (length == 0 || length >= path.size()) {
    throw std::runtime_error("GetModuleFileNameW failed for Weixin.dll");
  }
  path.resize(length);
  return path;
}

std::string file_version(const std::wstring& path) {
  DWORD ignored = 0;
  const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &ignored);
  if (size == 0) {
    return {};
  }
  std::vector<std::byte> storage(size);
  if (!GetFileVersionInfoW(path.c_str(), 0, size, storage.data())) {
    return {};
  }
  VS_FIXEDFILEINFO* info = nullptr;
  UINT info_size = 0;
  if (!VerQueryValueW(storage.data(), L"\\", reinterpret_cast<void**>(&info), &info_size) ||
      info == nullptr || info_size < sizeof(VS_FIXEDFILEINFO)) {
    return {};
  }
  std::ostringstream output;
  output << HIWORD(info->dwFileVersionMS) << '.' << LOWORD(info->dwFileVersionMS) << '.'
         << HIWORD(info->dwFileVersionLS) << '.' << LOWORD(info->dwFileVersionLS);
  return output.str();
}

std::string sha256_file(const std::wstring& path) {
  algorithm_handle algorithm;
  if (BCryptOpenAlgorithmProvider(algorithm.out(), BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
    throw std::runtime_error("BCryptOpenAlgorithmProvider(SHA256) failed");
  }

  DWORD object_size = 0;
  DWORD hash_size = 0;
  DWORD returned = 0;
  if (BCryptGetProperty(algorithm.get(),
        BCRYPT_OBJECT_LENGTH,
        reinterpret_cast<PUCHAR>(&object_size),
        sizeof(object_size),
        &returned,
        0) < 0 ||
      BCryptGetProperty(algorithm.get(),
        BCRYPT_HASH_LENGTH,
        reinterpret_cast<PUCHAR>(&hash_size),
        sizeof(hash_size),
        &returned,
        0) < 0) {
    throw std::runtime_error("BCryptGetProperty failed");
  }

  std::vector<UCHAR> object(object_size);
  hash_handle hash;
  if (BCryptCreateHash(
        algorithm.get(), hash.out(), object.data(), object_size, nullptr, 0, 0) < 0) {
    throw std::runtime_error("BCryptCreateHash failed");
  }

  std::ifstream input(std::filesystem::path(path), std::ios::binary);
  if (!input) {
    throw std::runtime_error("failed to open Weixin.dll for hashing");
  }
  std::array<char, 1024 * 1024> buffer{};
  while (input) {
    input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto count = input.gcount();
    if (count > 0 && BCryptHashData(hash.get(),
                       reinterpret_cast<PUCHAR>(buffer.data()),
                       static_cast<ULONG>(count),
                       0) < 0) {
      throw std::runtime_error("BCryptHashData failed");
    }
  }
  if (!input.eof()) {
    throw std::runtime_error("failed while reading Weixin.dll for hashing");
  }

  std::vector<UCHAR> digest(hash_size);
  if (BCryptFinishHash(hash.get(), digest.data(), hash_size, 0) < 0) {
    throw std::runtime_error("BCryptFinishHash failed");
  }
  std::ostringstream output;
  output << std::hex << std::setfill('0');
  for (const auto byte : digest) {
    output << std::setw(2) << static_cast<unsigned int>(byte);
  }
  return output.str();
}

} // namespace

weixin_fingerprint inspect_loaded_weixin() {
  weixin_fingerprint result;
  try {
    const auto module = GetModuleHandleW(L"Weixin.dll");
    if (module == nullptr) {
      result.detail = "Weixin.dll is not loaded in this process";
      return result;
    }
    const auto path = module_path(module);
    result.module_path = wide_to_utf8(path);
    result.file_version = file_version(path);
    result.sha256 = sha256_file(path);
    std::ranges::transform(result.sha256, result.sha256.begin(), [](unsigned char byte) {
      return static_cast<char>(std::tolower(byte));
    });
    result.match = result.file_version == "4.1.10.53" &&
                   result.sha256 == supported_weixin_sha256;
    result.detail = result.match ? "fingerprint matched" : "unsupported Weixin.dll fingerprint";
  }
  catch (const std::exception& error) {
    result.detail = error.what();
  }
  return result;
}

} // namespace ksana::bridge
