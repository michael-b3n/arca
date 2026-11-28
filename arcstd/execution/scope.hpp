#pragma once

#include <exception>
#include <functional>
#include <memory>

namespace arcstd::execution
{

///
/// Runs work on the thread pool. Destroyed, it requests a stop and waits for the work, so the work
/// may refer to whatever outlives the scope.
/// \warning Must be destroyed before main returns: the thread pool is a static, a scope that
/// outlives it ends the program.
///
class scope final
{
  // Typedefs
  struct impl;

  // Variables
  const std::unique_ptr<impl> impl_;

public: // Typedefs
  using work_type = std::move_only_function<void()>;
  using error_handler_type = std::move_only_function<void(std::exception_ptr)>;

public: // Structors
  scope();
  ~scope() noexcept;

public: // Modifiers
  ///
  /// Run \p work on the thread pool. An exception it throws goes to \p on_error on the pool
  /// thread, without one it is logged. Work launched after a stop is dropped.
  ///
  auto launch(work_type work, error_handler_type on_error = {}) -> void;

  ///
  /// Request a stop and wait for the launched work. Work launched afterwards is dropped.
  /// \warning Must not be called by the work or by its error handler.
  ///
  auto stop() noexcept -> void;
};

} // namespace arcstd::execution
