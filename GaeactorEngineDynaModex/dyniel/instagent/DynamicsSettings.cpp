#include "DynamicsSettings.h"
#include "InstagentGlobals.h"

namespace iagnt {

DynamicsSettings::DynamicsSettings(QObject* parent)
    : QObject(nullptr)
{

}

void DynamicsSettings::from_json(const QJsonObject &jo)
{
    InstagentDynamicsKeys c;
    this->dynPluginName  = jo[c.key_dynPluginName].toString("");
    this->dynKeyword   = jo[c.key_dynKeyword].toString("");
    this->dynAsDefault    = jo[c.key_dynAsDefault].toBool(false);
    this->dynSettings = jo[c.key_dynSettings].toObject();
}

void DynamicsSettings::to_json(QJsonObject &jo)
{
    InstagentDynamicsKeys c;
    jo[c.key_dynPluginName] = this->dynPluginName;
    jo[c.key_dynKeyword] = this->dynKeyword;
    jo[c.key_dynAsDefault] = this->dynAsDefault;
    jo[c.key_dynSettings] = this->dynSettings;
}

}


