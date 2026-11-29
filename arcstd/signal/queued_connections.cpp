#include "arcstd/signal/queued_connections.hpp"
#include "arcstd/util/exception.hpp"
#include "arcstd/util/log.hpp"

namespace arcstd::signal
{

///
///
queued_connections::queued_connections(execution::scope_factory& scope_factory)
  : scope_{scope_factory.make_scope()}
{
}

///
///
queued_connections::~queued_connections() noexcept
{
  try
  {
    disconnect();
  }
  catch(...)
  {
    LOG_ERROR("queued_connections destruction exception: {}", util::exception_report());
  }
}

///
///
auto queued_connections::disconnect() -> void
{
  connections_.clear();
  {
    const auto lock = std::scoped_lock{gate_->mtx};
    gate_->closed = true;
  }
  scope_->stop();
}

} // namespace arcstd::signal
