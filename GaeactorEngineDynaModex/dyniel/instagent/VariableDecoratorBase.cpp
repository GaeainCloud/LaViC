#include "VariableDecoratorBase.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"

namespace iagnt {

VariableDecoratorBase::VariableDecoratorBase(QObject *parent)
    : QObject(nullptr)
{

}

void VariableDecoratorBase::from_json(const QJsonObject &json)
{
    InstagentVarDecoratorKeys k;
    this->plugin_name_ = json[k.key_pluginName].toString();
    this->vardecorator_key_ = json[k.key_varDecoratorKey].toString();
    this->vardecorator_keyword_ = json[k.key_varDecoratorKeyword].toString();
    this->vardecorator_name_ = json[k.key_varDecoratorName].toString();
    this->vardecorator_name_i18n_ = json[k.key_varDecoratorNameI18n].toString();
    this->vardecorator_settings_ = json[k.key_varDecoratorSettings].toObject();
}

QString VariableDecoratorBase::plugin_name() const
{
    return this->plugin_name_;
}

void VariableDecoratorBase::bind_agent(Instagent *agent, QString &bind_key)
{
    this->agent_ = agent;
    this->bind_key_ = bind_key;
}

Instagent *VariableDecoratorBase::agent() const
{
    return agent_;
}

QString VariableDecoratorBase::bind_key() const
{
    return bind_key_;
}

void VariableDecoratorBase::set_bind_key(const QString &newBind_key)
{
    bind_key_ = newBind_key;
}

void VariableDecoratorBase::loadConfigFromJson(const QString &full_plugin_name)
{
    // use common functions to get settings json
    auto jsonpath = iagnt::InstagentCommon::get_vardecorator_plugin_json_path(full_plugin_name);
    auto json = iagnt::InstagentCommon::read_json_file_object(jsonpath);
    this->from_json(json);
}

QJsonObject VariableDecoratorBase::vardecorator_settings() const
{
    return vardecorator_settings_;
}

QString VariableDecoratorBase::vardecorator_name_i18n() const
{
    return vardecorator_name_i18n_;
}

QString VariableDecoratorBase::vardecorator_name() const
{
    return vardecorator_name_;
}

QString VariableDecoratorBase::vardecorator_keyword() const
{
    return vardecorator_keyword_;
}

QString VariableDecoratorBase::vardecorator_key() const
{
    return vardecorator_key_;
}



}
