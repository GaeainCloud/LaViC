#include "PluginConfig.h"

aos::PluginConfig::PluginConfig(QJsonObject json, QObject *parent)
    : QObject(parent)
    , index_(json["index"].toInt())
    , parent_(json["parent"].toInt())
    , core_(new PluginConfigCore(json["core"].toObject()))
{

}

int aos::PluginConfig::index() const
{
    return index_;
}

int aos::PluginConfig::parent() const
{
    return parent_;
}

aos::PluginConfigCore *aos::PluginConfig::core() const
{
    return core_;
}
