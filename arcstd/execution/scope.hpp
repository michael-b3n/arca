#pragma once

#include <exception>
#include <functional>

namespace arcstd::execution
{

///
/// Work one object launches on the threads of the application and stops before what the work uses
/// goes. The application implements it, \see scope_factory. Destroyed, a scope stops.
///
class scope
{
public: // Typedefs
  using work_type = std::move_only_function<void()>;
  using error_handler_type = std::move_only_function<void(std::exception_ptr)>;

public: // Structors
  virtual ~scope() noexcept = default;

public: // Modifiers
  ///
  /// Run \p work on another thread. An exception of the work goes to \p on_error, an empty handler
  /// leaves it to the scope, e.g. to log it. Work launched after a stop, or not started by then, is
  /// dropped.
  ///
  virtual auto launch(work_type work, error_handler_type on_error) -> void = 0;

  ///
  /// Request a stop and wait for the launched work. Work launched afterwards is dropped.
  /// \warning Must not be called by the work or by its error handler.
  ///
  virtual auto stop() noexcept -> void = 0;
};

} // namespace arcstd::execution
