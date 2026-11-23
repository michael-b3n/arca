#include "arcstd/execution/thread_pool.hpp"
#include "arcstd/execution/execution.hpp"
#include "arcstd/execution/thread_pool_spawn.hpp"
#include "arcstd/util/exception.hpp"
#include "arcstd/util/log.hpp"
#include "arcstd/util/no_destructor.hpp"

#include <beman/execution/detail/thread_pool_backend.hpp>

#include <exception>
#include <memory>
#include <mutex>
#include <utility>

namespace arcstd::execution
{
namespace
{

using backend_type = beman::execution::parallel_scheduler_replacement::parallel_scheduler_backend;

///
/// Threads with the scope of the work they run. Work leaves the scope only once it let go of the
/// threads: after the join, the owner holds them alone and is the one to join them.
///
struct thread_pool final
{
  // The scope is destroyed first, joined, then the backend joins its threads
  std::shared_ptr<backend_type> backend{
    std::make_shared<beman::execution::detail::thread_pool_backend>()
  };
  ex::simple_counting_scope scope;
};

///
/// Holds the current thread pool, created by the first launch.
///
struct thread_pool_holder final
{
  // Recursive: a launch holds it while the parallel scheduler asks for the backend
  std::recursive_mutex mtx;
  std::unique_ptr<thread_pool> pool;
};

///
/// \return the holder, never destroyed: its destructor would run too late, \see
/// shutdown_thread_pool
///
[[nodiscard]] auto pool_holder() -> thread_pool_holder&
{
  static auto instance = util::no_destructor<thread_pool_holder>{};
  return *instance;
}

///
/// \return the current pool of \p holder, created when missing. \p holder is locked.
///
[[nodiscard]] auto current_pool(thread_pool_holder& holder) -> thread_pool&
{
  if(!holder.pool)
  {
    holder.pool = std::make_unique<thread_pool>();
  }
  return *holder.pool;
}

///
/// Log the error launched work ended with, nobody else is left to receive it.
///
auto log_launch_error(const std::exception_ptr& error) noexcept -> void
{
  try
  {
    std::rethrow_exception(error);
  }
  catch(...)
  {
    LOG_ERROR("launched work failed: {}", util::exception_report());
  }
}

} // namespace

///
///
auto spawn_on_thread_pool(std::move_only_function<void()> work, ex::counting_scope::token token)
  -> void
{
  auto& holder = pool_holder();
  const auto lock = std::scoped_lock{holder.mtx};
  // Runs on the current pool and in its scope, the scheduler asks for the backend of this pool
  auto& pool = current_pool(holder);
  ex::spawn(
    ex::associate(
      ex::schedule(ex::get_parallel_scheduler()) | ex::then(std::move(work)) |
        ex::upon_error(&log_launch_error),
      pool.scope.get_token()
    ),
    token
  );
}

///
///
auto shutdown_thread_pool() noexcept -> void
{
  auto& holder = pool_holder();
  const auto pool = [&]
  {
    // Taken out, its scope is closed: work launched from now on starts a new pool
    const auto lock = std::scoped_lock{holder.mtx};
    return std::exchange(holder.pool, nullptr);
  }();
  if(pool)
  {
    ex::sync_wait(pool->scope.join());
  }
  // Destroyed here, its work let go of it: it joins its threads
}

} // namespace arcstd::execution

namespace beman::execution::parallel_scheduler_replacement
{

///
/// The backend of the parallel scheduler, in place of the one the library defaults to. That one is
/// a static of an inline function: no app can shut it down, and in a DLL it is destroyed after
/// Windows ended its threads, the join then never returns. The library offers this function to be
/// replaced, std::execution does the same.
///
auto query_parallel_scheduler_backend() -> std::shared_ptr<parallel_scheduler_backend>
{
  auto& holder = arcstd::execution::pool_holder();
  const auto lock = std::scoped_lock{holder.mtx};
  return arcstd::execution::current_pool(holder).backend;
}

} // namespace beman::execution::parallel_scheduler_replacement
