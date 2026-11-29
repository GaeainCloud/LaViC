#include "CognitiveBase.h"
#include "CognitiveClusterCommon.h"
#include "AosKernelCommon.h"

namespace cgntv {

CognitiveBase::CognitiveBase(QObject *parent)
    : QObject{parent},
    m_sendata_callback(nullptr)
{

}

CognitiveBase::~CognitiveBase()
{

}

void CognitiveBase::initialize()
{

}

void CognitiveBase::finalize()
{

}

void cgntv::CognitiveBase::set_deal_data_send_callback(sendata_callback _sendata_callback)
{
    m_sendata_callback = std::move(_sendata_callback);
}

void CognitiveBase::set_cgntvKeyword(const QString &_cgntvKeyword)
{
    cgntvKeyword = aos::AosKernelCommon::string_to_json_object(_cgntvKeyword);
}

void CognitiveBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = cgntv::CognitiveClusterCommon::get_plugin_json_path(plugin_name);
    auto json = cgntv::CognitiveClusterCommon::read_json_file_object(plugin_json_file_path);
    this->defaultSettingsJo = json["pluginDefaultSettings"].toObject();
}

const QJsonObject &CognitiveBase::getCgntvKeyword()
{
    return cgntvKeyword;
}

const QJsonObject& CognitiveBase::getDefaultSettingsJo()
{
    return defaultSettingsJo;
}




}


