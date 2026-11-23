#include <arcstd/execution/launch.hpp>
#include <arcstd/execution/scope.hpp>
#include <arcstd/execution/thread_pool.hpp>

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <thread>

namespace arcstd::execution
{

TEST_CASE("thread_pool_starts_anew_after_its_shutdown", "[execution]")
{
  const auto run_once = []
  {
    auto ran = std::atomic_bool{false};
    auto work = scope{};
    launch(
      [&]
      {
        ran = true;
        ran.notify_all();
      },
      work
    );
    ran.wait(false);
  };
  run_once();
  shutdown_thread_pool();
  run_once();
  // Twice is fine, and once without a pool too
  shutdown_thread_pool();
  shutdown_thread_pool();
}

TEST_CASE("thread_pool_waits_for_its_work_on_shutdown", "[execution]")
{
  using namespace std::chrono_literals;
  auto started = std::atomic_bool{false};
  auto done = std::atomic_bool{false};
  auto work = scope{};
  launch(
    [&]
    {
      started = true;
      started.notify_all();
      std::this_thread::sleep_for(50ms);
      done = true;
    },
    work
  );
  started.wait(false);
  shutdown_thread_pool();
  CHECK(done);
}

TEST_CASE("thread_pool_runs_work_launched_during_its_shutdown", "[execution]")
{
  using namespace std::chrono_literals;
  auto started = std::atomic_bool{false};
  auto ran = std::atomic_bool{false};
  {
    auto work = scope{};
    launch(
      [&]
      {
        started = true;
        started.notify_all();
        std::this_thread::sleep_for(50ms);
        // On a new pool, the scope waits for it
        launch([&] { ran = true; }, work);
      },
      work
    );
    started.wait(false);
    shutdown_thread_pool();
  }
  CHECK(ran);
  shutdown_thread_pool();
}

} // namespace arcstd::execution
