#include <ksana/core/parallel.h>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cstdlib>
#include <exception>
#include <mutex>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

namespace ksana::core {

namespace {

std::size_t automatic_worker_limit() {
  const auto hardware = static_cast<std::size_t>(std::thread::hardware_concurrency());
  return std::clamp<std::size_t>(hardware == 0 ? 1 : hardware, 1, 4);
}

std::size_t configured_worker_limit() {
  if (const char* raw = std::getenv("KSANA_PARALLEL_WORKERS")) {
    const std::string_view value(raw);
    std::size_t requested = 0;
    const auto end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, requested);
    if (result.ec == std::errc{} && result.ptr == end && requested >= 1 && requested <= 16) {
      return requested;
    }
  }
  return automatic_worker_limit();
}

} // namespace

std::size_t default_parallel_workers() {
  static const auto workers = configured_worker_limit();
  return workers;
}

std::size_t resolve_parallel_workers(
  std::size_t requested, std::size_t work, std::size_t minimum_work) {
  if (work < minimum_work) {
    return 1;
  }
  const auto wanted = requested == 0 ? default_parallel_workers() : requested;
  return std::max<std::size_t>(1, std::min(wanted, work));
}

void parallel_for(std::size_t count,
  std::size_t max_workers,
  const std::function<void(std::size_t)>& work,
  const cancellation_token* cancel) {
  if (count == 0) {
    return;
  }

  const auto workers = resolve_parallel_workers(max_workers, count, 2);
  if (workers == 1) {
    for (std::size_t index = 0; index < count; ++index) {
      if (cancel != nullptr && cancel->is_requested()) {
        throw operation_cancelled();
      }
      work(index);
    }
    return;
  }

  std::atomic<std::size_t> next { 0 };
  std::atomic<std::size_t> processed { 0 };
  std::atomic<bool> failed { false };
  std::exception_ptr first_error;
  std::mutex error_mutex;

  const auto run = [&]() {
    for (;;) {
      if (failed.load(std::memory_order_acquire)) {
        return;
      }
      if (cancel != nullptr && cancel->is_requested()) {
        return;
      }
      const auto index = next.fetch_add(1, std::memory_order_relaxed);
      if (index >= count) {
        return;
      }
      try {
        work(index);
        processed.fetch_add(1, std::memory_order_relaxed);
      }
      catch (...) {
        std::lock_guard lock(error_mutex);
        if (!first_error) {
          first_error = std::current_exception();
        }
        failed.store(true, std::memory_order_release);
        return;
      }
    }
  };

  std::vector<std::thread> threads;
  threads.reserve(workers - 1);
  for (std::size_t worker = 1; worker < workers; ++worker) {
    try {
      threads.emplace_back(run);
    }
    catch (const std::system_error&) {
      // Could not create more threads; the workers already running and the
      // calling thread still drain the remaining indices.
      break;
    }
  }
  run();
  for (auto& thread : threads) {
    thread.join();
  }
  if (first_error) {
    std::rethrow_exception(first_error);
  }
  if (cancel != nullptr && cancel->is_requested() &&
      processed.load(std::memory_order_relaxed) < count) {
    throw operation_cancelled();
  }
}

} // namespace ksana::core
