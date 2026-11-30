#include "arcqml/bridge/BridgeScript.hpp"
#include "arcqml/util/LocalPath.hpp"

#include <arcstd/lua/lua_engine.hpp>
#include <arcstd/util/exception.hpp>
#include <arcstd/util/log.hpp>

#include <QMetaObject>
#include <QStringList>
#include <QVariantMap>

#include <exception>
#include <expected>
#include <filesystem>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

namespace arcqml
{

///
///
BridgeScript::BridgeScript(
  std::shared_ptr<arcstd::lua::lua_engine> luaEngine,
  arcstd::execution::scope_factory& scopeFactory,
  const arcstd::util::non_owning_ptr<QObject> parent
)
  : QObject{parent}
  , luaEngine_{std::move(luaEngine)}
  , connections_{scopeFactory}
  , scope_{scopeFactory.make_scope()}
{
  luaEngine_->connect_queued(
    &arcstd::lua::lua_engine_signals::scripts_loaded,
    [this](const auto& result)
    {
      // The loading that stopped this one answers next
      if(result == std::unexpected{arcstd::lua::lua_engine_signals::error_code::stopped})
      {
        return;
      }
      QMetaObject::invokeMethod(
        this,
        [this]
        {
          updateScripts();
          if(loading_)
          {
            loading_ = false;
            emit loadingChanged();
          }
        },
        Qt::QueuedConnection
      );
    },
    connections_
  );
  updateScripts();
}

///
///
BridgeScript::~BridgeScript() noexcept = default;

///
///
void BridgeScript::loadScripts()
{
  load({});
}

///
///
void BridgeScript::importFiles(const QList<QUrl>& files)
{
  load(LocalPath::toLocalPaths(files));
}

///
///
void BridgeScript::disconnect()
{
  connections_.disconnect();
  scope_->stop();
}

///
///
void BridgeScript::load(std::vector<std::filesystem::path> files)
{
  if(loading_)
  {
    return;
  }
  loading_ = true;
  emit loadingChanged();
  LOG_DEBUG("load scripts anew: files_to_import={}", files.size());
  // Starting the loading waits for the one before to end, scripts_loaded ends the loading here
  auto importAndLoad = [this, files = std::move(files)]
  {
    std::ignore = luaEngine_->import_scripts(files);
    luaEngine_->load_scripts();
  };
  // A loading that can not start emits no scripts_loaded, so it ends the loading itself
  auto failed = [this](const std::exception_ptr& error)
  {
    LOG_ERROR("load scripts failed: {}", arcstd::util::exception_report(error));
    QMetaObject::invokeMethod(
      this,
      [this]
      {
        loading_ = false;
        emit loadingChanged();
      },
      Qt::QueuedConnection
    );
  };
  scope_->launch(std::move(importAndLoad), std::move(failed));
}

///
///
void BridgeScript::updateScripts()
{
  const auto toEntry = [](const auto& script)
  {
    const auto functions =
      script.second.functions |
      std::views::transform([](const auto& id) { return QString::fromStdString(id.string()); }) |
      std::ranges::to<QStringList>();
    auto entry = QVariantMap{};
    entry.insert(QStringLiteral("name"), QString::fromStdString(script.first));
    entry.insert(QStringLiteral("description"), QString::fromStdString(script.second.description));
    entry.insert(QStringLiteral("functions"), functions);
    return QVariant{entry};
  };
  const auto scripts = luaEngine_->scripts();
  scripts_ = scripts | std::views::transform(toEntry) | std::ranges::to<QVariantList>();
  emit scriptsChanged();
}

} // namespace arcqml
