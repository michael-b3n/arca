#pragma once

namespace arcstd::execution
{

///
/// Wait for the work on the thread pool, then destroy it and join its threads. Work launched
/// meanwhile or later starts a new pool. The app calls it last, once the objects that launch work
/// are gone. Without the call the pool is never destroyed: linked into a DLL, arcstd's statics are
/// destroyed after Windows ended the threads, joining them then would never return.
/// \warning Must not be called by launched work, it would wait for itself.
///
auto shutdown_thread_pool() noexcept -> void;

} // namespace arcstd::execution
