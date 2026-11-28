#pragma once

#ifndef ARCSTD_INTERNAL
  #error "private header of arcstd"
#endif

#include "arcstd/lua/detail/state_owner.hpp"
#include "arcstd/lua/lua_engine.hpp"
#include "arcstd/util/path.hpp"

#include <filesystem>
#include <functional>
#include <mutex>
#include <stop_token>
#include <string_view>
#include <thread>
#include <type_traits>
#include <vector>

namespace arcstd::lua
{

///
/// Loads the bundled and the user scripts into a Lua state on a thread of its own, one loading at
/// a time, and keeps what the scripts offer. The thread joins once destroyed.
///
class script_loader final
{
  // Typedefs
  using error_code = lua_engine_signals::error_code;
  using loading_result_type = lua_engine_signals::loading_result;

  // Variables
  const state_owner state_owner_;
  const lua_engine_settings settings_;
  const lua_engine::bundled_provider_type bundled_;
  const std::function<void(const loading_result_type&)> on_loaded_;
  mutable std::mutex mtx_;
  lua_engine::scripts_type scripts_;
  std::mutex thread_mtx_;
  std::jthread thread_;

public: // Typedefs
  using loaded_handler_type = std::remove_const_t<decltype(on_loaded_)>;

public: // Structors
  ///
  /// Loader into the state of \p owner with a copy of \p settings, which shares their setting
  /// store. \p bundled returns the bundled scripts, \p on_loaded gets the result of each loading on
  /// its thread.
  ///
  script_loader(
    const state_owner& owner,
    lua_engine_settings settings,
    lua_engine::bundled_provider_type bundled,
    loaded_handler_type on_loaded
  );

public: // Accessors
  ///
  /// \return the loaded scripts by name that offer each function of \p ids
  ///
  [[nodiscard]] auto scripts(const std::vector<util::path>& ids) const -> lua_engine::scripts_type;

public: // Modifiers
  ///
  /// Stop the loading running and wait for it, then load the scripts anew, \see
  /// lua_engine::load_scripts.
  ///
  auto load_scripts() -> void;

  ///
  /// Ask the loading running to stop after its current script.
  ///
  auto request_stop() -> void;

private: // Implementation
  auto load(const std::stop_token& stop_token) -> void;
  auto load_folder(const std::filesystem::path& folder, const std::stop_token& stop_token) -> void;
  auto load_script(std::string_view file, std::string_view code) -> void;
};

} // namespace arcstd::lua
