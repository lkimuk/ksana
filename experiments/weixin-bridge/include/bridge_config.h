#ifndef KSANA_EXPERIMENTAL_BRIDGE_CONFIG_H
#define KSANA_EXPERIMENTAL_BRIDGE_CONFIG_H

#include <filesystem>
#include <string>
#include <vector>

namespace ksana::bridge {

struct bridge_config {
  std::vector<std::filesystem::path> message_databases;
  std::filesystem::path key_cache;
  std::filesystem::path work_dir;
  std::string self_username;
  std::string room_a;
  std::string room_b;
  std::string room_a_label = "群A";
  std::string room_b_label = "群B";
  std::wstring pipe_name = LR"(\\.\pipe\ksana-weixin-bridge-v1)";
  int poll_ms = 300;
  int receive_debounce_ms = 350;
  int receive_rescan_ms = 500;
  bool dry_run = true;
  bool once = false;
};

bridge_config load_bridge_config(const std::filesystem::path& path);

} // namespace ksana::bridge

#endif
