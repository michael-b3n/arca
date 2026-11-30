#pragma once

#include <arcstd/execution/scope.hpp>
#include <arcstd/execution/scope_factory.hpp>

#include <atomic>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace arcstd::test_utils
{

///
/// Scope of the tests, it runs each work on a thread of its own.
///
class thread_scope final : public execution::scope
{
  // Variables
  mutable std::mutex mtx_;
  std::atomic_bool stopped_{false};
  std::vector<std::jthread> threads_;

public: // Structors
  thread_scope() = default;
  ~thread_scope() noexcept override;

  thread_scope(const thread_scope&) = delete;
  auto operator=(const thread_scope&) -> thread_scope& = delete;

public: // Modifiers
  ///
  /// Run \p work on a new thread, unless the scope stopped.
  ///
  auto launch(work_type work, error_handler_type on_error) -> void override;

  ///
  /// Drop the work not started and join the threads.
  ///
  auto stop() noexcept -> void override;
};

///
/// Scope factory of the tests, its scopes run each work on a thread of its own. An application
/// implements its own on its execution library.
///
class thread_scope_factory final : public execution::scope_factory
{
public: // Modifiers
  ///
  /// \return a new thread_scope
  ///
  [[nodiscard]] auto make_scope() -> std::unique_ptr<execution::scope> override;
};

///
///
inline thread_scope::~thread_scope() noexcept
{
  stop();
}

///
///
inline auto thread_scope::launch(work_type work, error_handler_type on_error) -> void
{
  const auto lock = std::scoped_lock{mtx_};
  if(stopped_)
  {
    return;
  }
  threads_.emplace_back(
    [this, work = std::move(work), on_error = std::move(on_error)] mutable
    {
      if(stopped_)
      {
        return;
      }
      try
      {
        work();
      }
      catch(...)
      {
        if(on_error)
        {
          on_error(std::current_exception());
        }
      }
    }
  );
}

///
///
inline auto thread_scope::stop() noexcept -> void
{
  auto threads = std::vector<std::jthread>{};
  {
    const auto lock = std::scoped_lock{mtx_};
    stopped_ = true;
    threads = std::exchange(threads_, {});
  }
  // Joined as they go, the work may still launch, which the stop drops
  threads.clear();
}

///
///
inline auto thread_scope_factory::make_scope() -> std::unique_ptr<execution::scope>
{
  return std::make_unique<thread_scope>();
}

} // namespace arcstd::test_utils
