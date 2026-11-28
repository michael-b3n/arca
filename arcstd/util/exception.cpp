#include "arcstd/util/exception.hpp"

#include <exception>
#include <format>
#include <string>
#include <utility>

namespace arcstd::util
{
namespace
{

///
/// \return the report of \p error, \see exception_report
///
[[nodiscard]] auto report(const std::exception_ptr& error) -> std::string
{
  try
  {
    if(!error)
    {
      throw exception{"exception_report called without an exception"};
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

} // namespace

///
///
auto exception_report() noexcept -> std::string
{
  return exception_report(std::current_exception());
}

///
///
auto exception_report(const std::exception_ptr& error) noexcept -> std::string
{
  try
  {
    return report(error);
  }
  catch(...)
  {
    return {}; // a non empty report needs memory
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
