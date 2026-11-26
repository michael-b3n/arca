#pragma once

#include <functional>
#include <memory>

namespace arcstd::execution
{

///
/// Scope of launched work, \see launch. Destroyed, it requests a stop and waits for the work, so
/// the work may refer to whatever outlives the scope.
///
class scope final
{
  // Friends
  friend auto launch(std::move_only_function<void()> work, scope& scope) -> void;

  // Typedefs
  struct impl;

  // Variables
  const std::unique_ptr<impl> impl_;

public: // Structors
  scope();
  ~scope() noexcept;

public: // Modifiers
  ///
  /// Request a stop and wait for the launched work. Work launched afterwards is dropped.
  /// \warning Must not be called by the work itself.
  ///
  auto stop() noexcept -> void;
};

} // namespace arcstd::execution
