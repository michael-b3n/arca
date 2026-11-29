#pragma once

#include <arcstd/execution/scope_factory.hpp>
#include <arcstd/setting/setting_store.hpp>
#include <arcstd/signal/queued_connections.hpp>
#include <arcstd/util/non_owning_ptr.hpp>

#include <QAbstractListModel>
#include <QList>
#include <QMetaEnum>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <QVariant>

#include <memory>
#include <vector>

namespace arcqml
{

///
/// List model providing settings for a ListView.
/// Settings whose path starts with "internal." are left out, they hold state the
/// application manages on its own and are not meant to be edited by the user.
///
class SettingsListModel final : public QAbstractListModel
{
  Q_OBJECT
  QML_ELEMENT

public: // Typedefs
  ///
  /// Enum for the setting value type.
  ///
  enum ValueType
  {
    BoolValueType,
    IntValueType,
    DoubleValueType,
    StringValueType,
    TimeValueType,
    PathValueType,
  };
  Q_ENUM(ValueType)

  ///
  /// Enum for the setting value wrapper type (none, optional, vector).
  ///
  enum WrapperType
  {
    NoneWrapperType,
    OptionalWrapperType,
    ListWrapperType,
  };
  Q_ENUM(WrapperType)

  ///
  /// Enum for the setting validator type (unbound, range, list).
  ///
  enum ValidatorType
  {
    UnboundValidatorType,
    RangeValidatorType,
    ListValidatorType,
  };
  Q_ENUM(ValidatorType)

private: // Typedefs
  ///
  /// ListModel Entry
  ///
  struct Entry final
  {
    // Role Variables
    std::string path;
    QStringList categories;
    ValueType valueType;
    WrapperType wrapperType;
    ValidatorType validatorType;
    QString postfix;
    arcstd::setting::setting_store::setting_type_erased_non_owning_ptr_variant_type setting;
  };

  // Variables
  std::shared_ptr<arcstd::setting::setting_store> settingStore_;
  std::vector<Entry> entries_;
  arcstd::signal::queued_connections connections_;

public: // Typedefs
  enum Role
  {
    PathRole = Qt::UserRole + 1,
    CategoriesRole,
    ValueTypeRole,
    WrapperTypeRole,
    ValidatorTypeRole,
    ValueRole,
    ListValidatorDataRole,
    PostfixRole,
    ///
    /// One past the last role of this model. Proxy models begin the roles they add here, so
    /// that a role added above cannot silently take a value one of them already uses.
    ///
    EndRole,
  };
  Q_ENUM(Role)

public: // Structors
  ///
  /// List the settings of \p settingStore, their changes arrive on a scope of \p scopeFactory.
  ///
  explicit SettingsListModel(
    std::shared_ptr<arcstd::setting::setting_store> settingStore,
    arcstd::execution::scope_factory& scopeFactory,
    arcstd::util::non_owning_ptr<QObject> parent = nullptr
  );
  ~SettingsListModel() noexcept override;

public: // Overrides
  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;
  bool setData(const QModelIndex& index, const QVariant& value, int role) override;
  Qt::ItemFlags flags(const QModelIndex& index) const override;

public: // Modifiers
  ///
  /// Disconnect from the setting store, the model follows no change from now on.
  ///
  void disconnect();

private: // Implementation
  void appendSetting(const std::string& path);
  void addSetting(const std::string& path, const auto& setting);
  void addEntry(std::string path, const auto& setting);
};

} // namespace arcqml
