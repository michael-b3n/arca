#pragma once

#ifndef ARCSTD_INTERNAL
  #error "private header of arcstd"
#endif

#include "arcstd/execution/execution.hpp"

#include <functional>

namespace arcstd::execution
{

///
/// Run \p work on the thread pool, detached in the scope of \p token. The pool waits for it on its
/// shutdown too, \see shutdown_thread_pool. An exception it throws is logged.
///
auto spawn_on_thread_pool(std::move_only_function<void()> work, ex::counting_scope::token token)
  -> void;

} // namespace arcstd::execution
