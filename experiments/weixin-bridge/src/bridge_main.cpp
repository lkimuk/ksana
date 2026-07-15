#include "adapter_client.h"
#include "bridge_config.h"
#include "bridge_router.h"
#include "bridge_state.h"
#include "database_change_monitor.h"
#include "live_message_source.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

std::atomic_bool stop_requested = false;

BOOL WINAPI console_handler(DWORD type) {
  if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT) {
    stop_requested.store(true);
    return TRUE;
  }
  return FALSE;
}

void observe_source(ksana::bridge::live_message_source& source,
  const ksana::bridge::bridge_router& router,
  ksana::bridge::bridge_state& state,
  bool baseline) {
  const auto started = std::chrono::steady_clock::now();
  const auto messages = source.scan();
  std::size_t inserted = 0;
  for (const auto& message : messages) {
    const auto decision = router.route(message);
    if (decision && state.observe(*decision, message, baseline)) {
      ++inserted;
      if (!baseline) {
        std::cout << "queued identity=" << decision->identity
                  << " source=" << decision->source_room
                  << " target=" << decision->target_room << '\n';
      }
    }
  }
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now() - started);
  std::cout << (baseline ? "baseline" : "scan") << " source=" << source.database_path()
            << " messages=" << messages.size() << " inserted=" << inserted
            << " elapsed_ms=" << elapsed.count() << '\n';
}

void deliver_pending(const ksana::bridge::bridge_config& config,
  ksana::bridge::bridge_state& state,
  ksana::bridge::adapter_client& adapter) {
  for (const auto& job : state.pending(20)) {
    if (config.dry_run) {
      std::cout << "dry-run delivered identity=" << job.identity
                << " target=" << job.target_room << '\n';
      state.mark_delivered(job.identity, "dry-run");
      continue;
    }

    try {
      const auto result = adapter.send_text(job.target_room, job.content);
      if (result.ok()) {
        state.mark_delivered(job.identity, result.detail);
        std::cout << "delivered identity=" << job.identity << " target=" << job.target_room
                  << '\n';
      } else {
        state.mark_failed(job.identity, result.detail);
        std::cerr << "send failed identity=" << job.identity << " code=" << result.code
                  << " detail=" << result.detail << '\n';
      }
    }
    catch (const std::exception& error) {
      state.mark_failed(job.identity, error.what());
      std::cerr << "adapter unavailable identity=" << job.identity
                << " detail=" << error.what() << '\n';
    }
  }
}

} // namespace

int main(int argc, char** argv) try {
  if (argc != 2) {
    std::cerr << "usage: ksana-bridge <bridge.conf>\n";
    return 2;
  }

  SetConsoleCtrlHandler(console_handler, TRUE);
  const auto config = ksana::bridge::load_bridge_config(argv[1]);
  std::filesystem::create_directories(config.work_dir);

  ksana::bridge::bridge_state state(config.work_dir / "bridge-state.sqlite");
  ksana::bridge::bridge_router router(config.self_username,
    config.room_a,
    config.room_b,
    config.room_a_label,
    config.room_b_label);
  ksana::bridge::adapter_client adapter(config.pipe_name);

  std::vector<ksana::bridge::live_message_source> sources;
  sources.reserve(config.message_databases.size());
  for (std::size_t index = 0; index < config.message_databases.size(); ++index) {
    sources.emplace_back(config.message_databases[index],
      config.key_cache,
      config.work_dir,
      config.self_username,
      index);
  }
  ksana::bridge::database_change_monitor change_monitor(config.message_databases);

  std::cout << "ksana bridge starting mode=" << (config.dry_run ? "dry-run" : "send")
            << " sources=" << sources.size()
            << " receive_monitor=" << (change_monitor.active() ? "directory-events" : "polling")
            << " watched_directories=" << change_monitor.watched_directory_count() << '\n';
  for (auto& source : sources) {
    const auto key = source.source_key();
    const bool baseline = !state.source_initialized(key);
    observe_source(source, router, state, baseline);
    if (baseline) {
      state.mark_source_initialized(key);
    }
  }
  deliver_pending(config, state, adapter);
  if (config.once) {
    std::cout << "ksana bridge one-shot complete\n";
    return 0;
  }

  using steady_clock = std::chrono::steady_clock;
  const auto poll_interval = std::chrono::milliseconds(config.poll_ms);
  const auto debounce_interval = std::chrono::milliseconds(config.receive_debounce_ms);
  const auto rescan_interval = std::chrono::milliseconds(config.receive_rescan_ms);
  auto next_poll = steady_clock::now() + poll_interval;
  std::vector<std::optional<steady_clock::time_point>> rescan_due(sources.size());

  while (!stop_requested.load()) {
    auto wake_at = next_poll;
    for (const auto& due : rescan_due) {
      if (due && *due < wake_at) {
        wake_at = *due;
      }
    }
    const auto before_wait = steady_clock::now();
    const auto wait_for = wake_at <= before_wait
                            ? std::chrono::milliseconds::zero()
                            : std::chrono::duration_cast<std::chrono::milliseconds>(
                                wake_at - before_wait);
    auto event_indices = change_monitor.wait_for_changes(wait_for);
    if (stop_requested.load()) {
      break;
    }

    if (!event_indices.empty()) {
      const auto debounce_until = steady_clock::now() + debounce_interval;
      while (steady_clock::now() < debounce_until) {
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
          debounce_until - steady_clock::now());
        if (remaining <= std::chrono::milliseconds::zero()) {
          break;
        }
        auto more = change_monitor.wait_for_changes(remaining);
        event_indices.insert(event_indices.end(), more.begin(), more.end());
      }
      std::ranges::sort(event_indices);
      event_indices.erase(std::unique(event_indices.begin(), event_indices.end()),
        event_indices.end());
    }

    std::vector<bool> scan_requested(sources.size(), false);
    const auto now = steady_clock::now();
    for (const auto index : event_indices) {
      if (index >= sources.size()) {
        continue;
      }
      scan_requested[index] = true;
      rescan_due[index] = now + rescan_interval;
    }
    for (std::size_t index = 0; index < rescan_due.size(); ++index) {
      if (rescan_due[index] && *rescan_due[index] <= now) {
        scan_requested[index] = true;
        rescan_due[index].reset();
      }
    }
    if (now >= next_poll) {
      for (std::size_t index = 0; index < sources.size(); ++index) {
        if (sources[index].changed()) {
          scan_requested[index] = true;
        }
      }
      next_poll = now + poll_interval;
    }

    for (std::size_t index = 0; index < sources.size(); ++index) {
      if (!scan_requested[index]) {
        continue;
      }
      try {
        observe_source(sources[index], router, state, false);
      }
      catch (const std::exception& error) {
        std::cerr << "source scan failed path=" << sources[index].database_path()
                  << " detail=" << error.what() << '\n';
      }
    }
    deliver_pending(config, state, adapter);
  }

  std::cout << "ksana bridge stopped\n";
  return 0;
} catch (const std::exception& error) {
  std::cerr << "error: " << error.what() << '\n';
  return 1;
}
