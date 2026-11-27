#include "arcstd/execution/scope.hpp"
#include "arcstd/execution/detail/execution.hpp"
#include "arcstd/util/exception.hpp"
#include "arcstd/util/log.hpp"

#include <exception>
#include <memory>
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
auto scope::launch(work_type work, error_handler_type on_error) -> void
{
  auto handle_error =
    [on_error = std::move(on_error)](const std::exception_ptr& error) mutable noexcept
  {
    try
    {
      if(on_error)
      {
        on_error(error);
      }
      else
      {
        LOG_ERROR("launched work failed: {}", util::exception_report(error));
      }
    }
    catch(...)
    {
      LOG_ERROR("error handler of launched work failed: {}", util::exception_report());
    }
  };
  // The thread pool is a static of the library, it joins its threads at the exit of the executable
  ex::spawn(
    ex::schedule(ex::get_parallel_scheduler()) | ex::then(std::move(work)) |
      ex::upon_error(std::move(handle_error)),
    impl_->scope.get_token()
  );
}

///
///
auto scope::stop() noexcept -> void
{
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
