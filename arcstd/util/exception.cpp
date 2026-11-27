#include "arcstd/util/exception.hpp"

#include <exception>
#include <format>
#include <string>
#include <utility>

namespace arcstd::util
{

///
///
auto exception_report() -> std::string
{
  return exception_report(std::current_exception());
}

///
///
auto exception_report(const std::exception_ptr& error) -> std::string
{
  try
  {
    if(!error)
    {
      throw exception{"exception_report called with no active exception"};
    }
    std::rethrow_exception(error);
  }
  catch(const exception& e)
  {
    return std::format("{}", e);
  }
  catch(const std::exception& e)
  {
    return std::format("{}", e.what());
  }
  catch(...)
  {
    return std::string{"unknown exception"};
  }
}

///
///
exception::exception(
  const std::string& error, const std::source_location& loc, std::stacktrace stacktrace
)
  : std::runtime_error{error}
  , location_{loc}
  , stacktrace_{std::move(stacktrace)}
{
}

///
///
auto exception::where() const -> const std::source_location&
{
  return location_;
}

///
///
auto exception::stack() const -> const std::stacktrace&
{
  return stacktrace_;
}

} // namespace arcstd::util
