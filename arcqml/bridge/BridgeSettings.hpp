#pragma once

#include "arcqml/bridge/SettingBinding.hpp"

#include <arcstd/execution/scope_factory.hpp>
#include <arcstd/util/non_owning_ptr.hpp>

#include <QObject>
#include <QString>
#include <QtQml/qqmlengine.h>
#include <QtQmlIntegration/qqmlintegration.h>
#include <QVariant>
#include <QVariantList>

#include <functional>
#include <map>
#include <memory>

namespace arcstd::setting
{
class setting_store;
} // namespace arcstd::setting

namespace arcqml
{

///
/// QML settings registry, creates the setting bindings of the QML layer. Owned by the application,
/// it is created before the QML engine loads and outlives it.
/// \see SettingBinding
///
class BridgeSettings final : public QObject
{
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

  // Variables
  const std::shared_ptr<arcstd::setting::setting_store> settingStore_;
  const arcstd::util::non_owning_ptr<arcstd::execution::scope_factory> scopeFactory_;
  std::map<QString, std::unique_ptr<SettingBinding>> bindings_;

public: // Static interface
  ///
  /// Access the instance the QML layer operates on.
  /// \return the instance, nullptr if no instance exists
  ///
  [[nodiscard]] static arcstd::util::non_owning_ptr<BridgeSettings> instance();

  ///
  /// QML singleton factory. The returned instance stays owned by the application.
  /// \return the instance, nullptr if no instance exists
  ///
  static BridgeSettings* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);

public: // Structors
  ///
  /// Create the setting bindings on \p settingStore, their changes arrive on a scope of
  /// \p scopeFactory.
  ///
  explicit BridgeSettings(
    std::shared_ptr<arcstd::setting::setting_store> settingStore,
    arcstd::execution::scope_factory& scopeFactory,
    arcstd::util::non_owning_ptr<QObject> parent = nullptr
  );
  ~BridgeSettings() noexcept override;

public: // Accessors
  ///
  /// Access the setting store all setting bindings operate on.
  /// \return setting store
  ///
  [[nodiscard]] const std::shared_ptr<arcstd::setting::setting_store>& settingStore() const;

  ///
  /// Check if a setting with the specified path exists.
  /// \return true if the setting exists, false otherwise
  ///
  Q_INVOKABLE bool contains(const QString& path) const;

public: // Modifiers
  ///
  /// Access the binding of \p path, creating it and the setting on first access. All callers share
  /// one binding, the default value of the first call wins.
  /// \return setting binding owned by this registry, nullptr if none could be created
  ///
  Q_INVOKABLE SettingBinding* binding(const QString& path, const QVariant& defaultValue);

  ///
  /// Access a binding like above, a new setting takes only the values of \p available.
  /// \return setting binding owned by this registry, nullptr if none could be created
  ///
  Q_INVOKABLE SettingBinding* binding(
    const QString& path, const QVariant& defaultValue, const QVariantList& available
  );

  ///
  /// Access a binding like above, a new number setting takes values from \p minimum
  /// to \p maximum, whole numbers stay below \p maximum.
  /// \return setting binding owned by this registry, nullptr if none could be created
  ///
  Q_INVOKABLE SettingBinding* binding(
    const QString& path,
    const QVariant& defaultValue,
    const QVariant& minimum,
    const QVariant& maximum
  );

private: // Implementation
  ///
  /// \return the binding of \p path, otherwise the one \p create returns, nullptr if there is no
  /// path
  ///
  [[nodiscard]] SettingBinding* bindingOf(
    const QString& path,
    const QVariant& defaultValue,
    const std::function<std::unique_ptr<SettingBinding>()>& create
  );
};

} // namespace arcqml
