#pragma once

#include "arcstd/web_export.hpp"

#include <string_view>

namespace arcstd::web
{

///
/// \return true if \p url is a valid url of a web page, one of http or https
///
[[nodiscard]] ARCSTD_WEB_EXPORT auto is_web_url(std::string_view url) -> bool;

} // namespace arcstd::web
