#include "arcstd/execution/scope.hpp"
#include "arcstd/execution/execution.hpp"
#include "arcstd/execution/launch.hpp"
#include "arcstd/execution/thread_pool_spawn.hpp"
#include "arcstd/util/exception.hpp"
#include "arcstd/util/log.hpp"

#include <utility>

namespace arcstd::execution
{

///
/// What the scope keeps of the execution library.
///
struct scope::impl final
{
  ex::counting_scope scope;
};

///
///
auto launch(std::move_only_function<void()> work, scope& scope) -> void
{
  spawn_on_thread_pool(std::move(work), scope.impl_->scope.get_token());
}

///
///
scope::scope()
  : impl_{std::make_unique<impl>()}
{
}

///
///
scope::~scope() noexcept
{
  stop();
}

///
///
auto scope::stop() noexcept -> void
{
  const auto lock = std::scoped_lock{mtx_};
  if(std::exchange(stopped_, true))
  {
    return;
  }
  try
  {
    impl_->scope.request_stop();
    ex::sync_wait(impl_->scope.join());
  }
  catch(...)
  {
    LOG_ERROR("scope exception: {}", util::exception_report());
  }
}

} // namespace arcstd::execution
