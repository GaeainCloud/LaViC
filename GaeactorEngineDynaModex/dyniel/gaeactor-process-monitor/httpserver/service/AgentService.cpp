
#include "AgentService.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "AosKernelCommon.h"

#include "redismanager.h"
#include <QDir>
#include "runningmodeconfig.h"
#include "AosKernelCommon.h"
#include "DataBaseSaveManager.h"
#include "TaskFlowManager.h"

AgentService::AgentService()
{
    m_jsonmapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    m_jsonmapper->getSerializer()->getConfig()->useBeautifier = false;
}

AgentService::~AgentService()
{

}

oatpp::Object<System_evaluate_plan_Dto> AgentService::inputSystemEvaluatePlan(const oatpp::Object<System_evaluate_plan_Dto> &dto)
{
    return geactorprocessmonitor::TaskFlowManager::getInstance().inputSystemEvaluatePlan(dto);
}

oatpp::Object<System_evaluate_result_Dto> AgentService::getSystemEvaluatePlanResult()
{
    auto resultobj = geactorprocessmonitor::TaskFlowManager::getInstance().getSystemEvaluatePlanResult();
//    qDebug()<<resultobj;
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultobj).toStdString();
    oatpp::Object<System_evaluate_result_Dto> result = m_jsonmapper->readFromString<oatpp::Object<System_evaluate_result_Dto>>(str);
    return result;
}


void AgentService::setDataCallback(http_receive_callback func)
{
    m_httpreceive_callback = std::move(func);
}


