#pragma once

#include <arcstd/lua/lua_engine.hpp>
#include <arcstd/setting/setting_store.hpp>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <expected>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <tuple>

namespace arcstd::test_utils
{

///
/// Settings in \p data_folder with the script settings written before a engine reads them. The user
/// scripts are the folder "scripts" in it.
///
[[nodiscard]] inline auto make_script_settings(
  const std::filesystem::path& data_folder, const bool enabled = false
) -> std::shared_ptr<setting::setting_store>
{
  {
    const auto writer = std::make_shared<setting::setting_store>(data_folder);
    const auto settings = lua::lua_engine_settings{writer};
    std::ignore = settings.enabled->value(enabled);
  }
  return std::make_shared<setting::setting_store>(data_folder);
}

///
/// Load the scripts of \p engine and wait for scripts_loaded.
/// \return what scripts_loaded tells
///
[[nodiscard]] inline auto scripts_loaded(lua::lua_engine& engine)
  -> std::expected<void, lua::lua_engine_signals::error_code>
{
  using loaded_type = std::expected<void, lua::lua_engine_signals::error_code>;
  const auto answer = std::make_shared<std::promise<loaded_type>>();
  auto done = answer->get_future();
  const auto connection = engine.connect(
    &lua::lua_engine_signals::scripts_loaded,
    [answer](const loaded_type& loaded) { answer->set_value(loaded); }
  );
  engine.load_scripts();
  REQUIRE(done.wait_for(std::chrono::seconds{10}) == std::future_status::ready);
  return done.get();
}

///
/// Load the scripts of \p engine and wait until all are loaded.
///
inline auto load_scripts(lua::lua_engine& engine) -> void
{
  REQUIRE(scripts_loaded(engine).has_value());
}

///
/// \return what \p code returns as T, run as a user script of \p engine, std::nullopt if it failed
/// or returns no T
///
template<lua::value_castable T>
[[nodiscard]] auto script_value(const lua::lua_engine& engine, const std::string& code)
  -> std::optional<T>
{
  return engine.run_script("test.lua", code)
    .and_then([](const lua::value& value) { return lua::from_value<T>(value); });
}

///
/// \return no bundled scripts, for a engine script that loads only the scripts of the test
///
[[nodiscard]] inline auto no_bundled() -> std::span<const lua::lua_engine::embedded_script_type>
{
  return {};
}

} // namespace arcstd::test_utils
