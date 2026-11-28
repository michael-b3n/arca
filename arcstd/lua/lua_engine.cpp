#include "arcstd/lua/lua_engine.hpp"
#include "arcstd/lua/detail/names.hpp"
#include "arcstd/lua/detail/script_loader.hpp"
#include "arcstd/lua/detail/sol.hpp"
#include "arcstd/lua/detail/sol_conversion.hpp"
#include "arcstd/lua/detail/state.hpp"
#include "arcstd/lua/detail/state_owner.hpp"
#include "arcstd/util/log.hpp"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

namespace arcstd::lua
{

///
///
lua_engine_settings::lua_engine_settings(std::shared_ptr<setting::setting_store> setting_store)
  : setting_store_{std::move(setting_store)}
  , enabled{setting_store_->create_setting("lua.enabled", true)}
  , folder{setting_store_->data_folder() / folder_name}
{
}

///
///
lua_engine::lua_engine(
  std::shared_ptr<setting::setting_store> setting_store, bundled_provider_type bundled
)
  : settings_{std::move(setting_store)}
  , state_owner_{std::make_unique<state_owner>()}
  , script_loader_{std::make_unique<script_loader>(
      *state_owner_,
      settings_,
      std::move(bundled),
      [this](const auto& result) { notify(&signals_type::scripts_loaded, result); }
    )}
{
}

///
///
lua_engine::~lua_engine() noexcept
{
  // The loading ends after its script, which is stopped as it may run endlessly. The loader joins
  // once destroyed, the loading tells it stopped.
  script_loader_->request_stop();
  shutdown();
  // Waits for the running script
  const auto lock = this->lock();
}

///
///
auto lua_engine::settings() const -> const lua_engine_settings&
{
  return settings_;
}

///
///
auto lua_engine::lock() const -> lock_type
{
  return lock_type{std::make_shared<state>(state_owner_->lock())};
}

///
///
auto lua_engine::load_scripts() -> void
{
  script_loader_->load_scripts();
}

///
///
auto lua_engine::import_scripts(const std::vector<std::filesystem::path>& files) const
  -> std::size_t
{
  const auto& folder = settings().folder;
  auto error = std::error_code{};
  std::ignore = std::filesystem::create_directories(folder, error);
  const auto copy = [&](const std::filesystem::path& file)
  {
    if(
      file.extension() != ".lua" || !std::filesystem::is_regular_file(file, error) ||
      std::filesystem::equivalent(file.parent_path(), folder, error)
    )
    {
      LOG_WARN("script file not imported: file=\"{}\"", file.generic_string());
      return false;
    }
    const auto target = folder / file.filename();
    const auto replaced = std::filesystem::exists(target, error);
    if(!std::filesystem::copy_file(
         file, target, std::filesystem::copy_options::overwrite_existing, error
       ))
    {
      LOG_ERROR(
        "failed to copy script file: file=\"{}\", error={}", file.generic_string(), error.message()
      );
      return false;
    }
    LOG_INFO(
      "script file {}: file_name=\"{}\"", replaced ? "replaced" : "copied", file.filename().string()
    );
    return true;
  };
  return static_cast<std::size_t>(std::ranges::count_if(files, copy));
}

///
///
auto lua_engine::run_script(const std::string_view name, const std::string_view code) const
  -> std::optional<value>
{
  auto state = state_owner_->lock();
  return state.run_script(name, code)
    .transform([](const sol::object& returned) { return from_sol(returned); });
}

///
///
auto lua_engine::shutdown() const noexcept -> void
{
  state_owner_->shutdown();
}

///
///
auto lua_engine::scripts(const std::vector<util::path>& ids) const -> scripts_type
{
  return script_loader_->scripts(ids);
}

///
///
auto lua_engine::register_function(const util::path& p, function function) const
  -> registration_type
{
  return state_owner_->lock().register_function(p, std::move(function));
}

///
///
auto lua_engine::register_functions(const util::path& p, function_table functions) const
  -> registration_type
{
  return state_owner_->lock().register_functions(p, std::move(functions));
}

///
///
auto lua_engine::call(
  const script_name_type& script, const util::path& id, const value& input
) const -> std::optional<value>
{
  auto state = state_owner_->lock();
  const auto function = state->traverse_get<sol::optional<sol::protected_function>>(
    names::node_root, names::node_system, names::node_scripts, script, id.string()
  );
  if(!function)
  {
    return std::nullopt;
  }
  return state.call(*function, to_sol(state->lua_state(), input))
    .transform([](const sol::object& result) { return from_sol(result); });
}

} // namespace arcstd::lua
