#pragma once

#include "arcstd/execution/scope.hpp"

#include <memory>

namespace arcstd::execution
{

///
/// Makes the scopes of the objects of arcstd, so their work runs on the threads of the application.
/// The application implements it on its execution library and owns it.
/// \warning Must outlive the scopes it made.
///
class scope_factory
{
public: // Structors
  virtual ~scope_factory() noexcept = default;

public: // Modifiers
  ///
  /// \return a new scope, never nullptr
  ///
  [[nodiscard]] virtual auto make_scope() -> std::unique_ptr<scope> = 0;
};

} // namespace arcstd::execution
