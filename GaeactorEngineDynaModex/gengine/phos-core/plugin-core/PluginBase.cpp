
#include "PluginBase.h"
#include "AosKernelCommon.h"

aos::PluginBase::PluginBase(const QString &name, QObject *parent)
    : QObject(parent)
    , plugin_name_(name)
{
    // reading the config json
    const QJsonObject plugin_json = aos::AosKernelCommon::get_aos_kernel_plugin_config(name);
    this->notes_ = plugin_json[PLUGIN_JSON_NOTES].toArray();
    this->settings_ = plugin_json[PLUGIN_JSON_CONFIGS_CORE_SETTINGS].toObject();
}

aos::PluginBase::~PluginBase()
{
}

QString aos::PluginBase::plugin_name() const
{
    return plugin_name_;
}

aos::PluginType aos::PluginBase::plugin_type() const
{
    return plugin_type_;
}

QJsonArray aos::PluginBase::notes() const
{
    return notes_;
}

void aos::PluginBase::set_settings(QJsonObject settings)
{
    this->settings_ = settings;
}

QJsonObject aos::PluginBase::settings_for_display()
{
    QJsonObject s;
    s[PLUGIN_JSON_CONFIGS_CORE_SETTINGS] = settings();
    s[PLUGIN_JSON_CONFIGS_NAME] = this->plugin_name();
    return s;
}

QString aos::PluginBase::settingskey()
{
    return aos::AosKernelCommon::json_object_to_string(this->settings());
}

QJsonObject aos::PluginBase::settings() const
{
    return settings_;
}
