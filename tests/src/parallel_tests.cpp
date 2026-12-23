#include <ksana/core/parallel.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

void expect(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

void runs_every_index_exactly_once() {
  constexpr std::size_t count = 97;
  for (const std::size_t workers : { 1u, 2u, 4u, 16u }) {
    std::vector<int> visits(count, 0);
    ksana::core::parallel_for(count, workers, [&](std::size_t index) {
      ++visits[index];
    });
    for (const auto visit : visits) {
      expect(visit == 1, "parallel_for must process each index exactly once");
    }
  }
}

void handles_empty_input() {
  bool called = false;
  ksana::core::parallel_for(0, 4, [&](std::size_t) { called = true; });
  expect(!called, "parallel_for must not call work for an empty range");
}

void runs_small_ranges_inline() {
  const auto caller = std::this_thread::get_id();
  ksana::core::parallel_for(1, 0, [&](std::size_t) {
    expect(std::this_thread::get_id() == caller, "single item must run on the calling thread");
  });
  ksana::core::parallel_for(4, 1, [&](std::size_t) {
    expect(std::this_thread::get_id() == caller, "max_workers 1 must run on the calling thread");
  });
}

void rethrows_the_first_failure_after_in_flight_work_finishes() {
  std::atomic<std::size_t> started { 0 };
  std::atomic<std::size_t> finished { 0 };
  bool caught = false;
  try {
    ksana::core::parallel_for(16, 4, [&](std::size_t index) {
      started.fetch_add(1);
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
      finished.fetch_add(1);
      if (index == 3) {
        throw std::runtime_error("expected failure");
      }
    });
  }
  catch (const std::runtime_error& error) {
    caught = std::string(error.what()) == "expected failure";
  }
  expect(caught, "parallel_for must rethrow the work item exception");
  expect(started.load() == finished.load(), "parallel_for must join in-flight work before throwing");
}

void default_workers_are_bounded() {
  const auto workers = ksana::core::default_parallel_workers();
  expect(workers >= 1 && workers <= 16, "worker count must respect the configuration range");
}

void worker_policy_clamps_to_work_and_respects_minimum() {
  using ksana::core::resolve_parallel_workers;
  expect(resolve_parallel_workers(0, 0, 2) == 1, "no work must run inline");
  expect(resolve_parallel_workers(0, 1, 2) == 1, "below the minimum must run inline");
  expect(resolve_parallel_workers(8, 1, 2) == 1, "below the minimum must run inline");
  expect(resolve_parallel_workers(1, 16, 2) == 1, "explicit 1 must run inline");
  expect(resolve_parallel_workers(0, 16, 2) == ksana::core::default_parallel_workers(),
    "automatic policy must use the default worker count");
  expect(resolve_parallel_workers(8, 3, 2) == 3, "worker count must not exceed the work items");
}

void cancellation_stops_new_items_and_throws() {
  ksana::core::cancellation_token cancel;
  std::atomic<std::size_t> started { 0 };
  cancel.request();
  bool cancelled = false;
  try {
    ksana::core::parallel_for(100, 4, [&](std::size_t) { started.fetch_add(1); }, &cancel);
  }
  catch (const ksana::core::operation_cancelled&) {
    cancelled = true;
  }
  expect(cancelled, "a requested cancellation must throw operation_cancelled");
  expect(started.load() == 0, "no work may start after cancellation");

  // Single-thread path must honour the token as well.
  ksana::core::cancellation_token inline_cancel;
  inline_cancel.request();
  cancelled = false;
  try {
    ksana::core::parallel_for(4, 1, [](std::size_t) {}, &inline_cancel);
  }
  catch (const ksana::core::operation_cancelled&) {
    cancelled = true;
  }
  expect(cancelled, "inline path must throw operation_cancelled");
}

void cancellation_mid_run_leaves_unprocessed_items() {
  ksana::core::cancellation_token cancel;
  std::atomic<std::size_t> started { 0 };
  bool cancelled = false;
  try {
    ksana::core::parallel_for(64, 2, [&](std::size_t index) {
      started.fetch_add(1);
      if (index == 0) {
        cancel.request();
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }, &cancel);
  }
  catch (const ksana::core::operation_cancelled&) {
    cancelled = true;
  }
  expect(cancelled, "mid-run cancellation with leftover items must throw");
  expect(started.load() < 64, "cancellation must skip remaining items");
}

void unrequested_token_does_not_affect_results() {
  ksana::core::cancellation_token cancel;
  std::atomic<std::size_t> processed { 0 };
  ksana::core::parallel_for(32, 4, [&](std::size_t) { processed.fetch_add(1); }, &cancel);
  expect(processed.load() == 32, "an unrequested token must not skip work");
  expect(!cancel.is_requested(), "token must stay unrequested");
}

} // namespace

int main(int argc, char** argv) {
  try {
    if (argc == 2) {
      const auto workers = ksana::core::default_parallel_workers();
      if (std::string(argv[1]) == "auto") {
        expect(workers >= 1 && workers <= 4, "automatic limit must stay within 1..4");
      }
      else {
        expect(workers == std::stoul(argv[1]), "worker configuration was not applied");
      }
    }
    runs_every_index_exactly_once();
    handles_empty_input();
    runs_small_ranges_inline();
    rethrows_the_first_failure_after_in_flight_work_finishes();
    default_workers_are_bounded();
    worker_policy_clamps_to_work_and_respects_minimum();
    cancellation_stops_new_items_and_throws();
    cancellation_mid_run_leaves_unprocessed_items();
    unrequested_token_does_not_affect_results();
    return 0;
  }
  catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
