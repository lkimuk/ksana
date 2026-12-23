#ifndef KSANA_CORE_PARALLEL_H
#define KSANA_CORE_PARALLEL_H

#include <atomic>
#include <cstddef>
#include <functional>
#include <stdexcept>

namespace ksana::core {

// Upper bound on worker threads for independent per-file / per-database work.
// Kept small on purpose: for local disk-bound work, more workers than this
// mostly add contention instead of throughput. Can be overridden for tuning
// with the KSANA_PARALLEL_WORKERS environment variable (1..16); the value is
// read once per process.
std::size_t default_parallel_workers();

// Cooperative cancellation shared between a caller and running workers.
// request() may be called from any thread; workers observe it at their next
// check point and stop without starting new work.
class cancellation_token {
public:
  void request() noexcept { cancelled_.store(true, std::memory_order_release); }
  [[nodiscard]] bool is_requested() const noexcept {
    return cancelled_.load(std::memory_order_acquire);
  }
  void reset() noexcept { cancelled_.store(false, std::memory_order_release); }

private:
  std::atomic<bool> cancelled_ { false };
};

// Thrown by operations interrupted through a cancellation_token.
class operation_cancelled : public std::runtime_error {
public:
  operation_cancelled() : std::runtime_error("operation cancelled") {}
};

// Shared worker-count policy for option structs that expose max_workers:
//   0   -> automatic: default_parallel_workers(), or 1 below min_work
//   1   -> calling thread only (inline)
//   N>1 -> min(N, work), but never more than 1 below min_work
// minimum_work is the number of independent units (databases, pages, chunks)
// below which threading costs more than it saves.
std::size_t resolve_parallel_workers(
  std::size_t requested, std::size_t work, std::size_t minimum_work);

// Runs work(index) for every index in [0, count). The caller participates.
// As with resolve_parallel_workers, 0 selects the default and 1 runs inline.
// Work items must be independent; execution order is unspecified. Workers
// observe cancellation or failure between items and join before return.
// The first recorded exception takes precedence over incomplete work; skipped
// items due to cancellation otherwise cause operation_cancelled.
void parallel_for(std::size_t count,
  std::size_t max_workers,
  const std::function<void(std::size_t)>& work,
  const cancellation_token* cancel = nullptr);

} // namespace ksana::core

#endif // KSANA_CORE_PARALLEL_H
