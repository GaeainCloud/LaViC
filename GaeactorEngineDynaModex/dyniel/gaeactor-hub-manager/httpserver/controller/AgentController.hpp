#pragma execution_character_set("utf-8")
#ifndef AGENT_CONTROLLER_H
#define AGENT_CONTROLLER_H

#include "../service/AgentService.hpp"
#include "../dto/StatusDto.hpp"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include "settingsconfig.h"

#include OATPP_CODEGEN_BEGIN(ApiController) //<- Begin Codegen


//#define CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_ORIGIN "*"
//#define CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_METHODS "GET, POST, PUT, OPTIONS, DELETE"
//#define CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_HEADERS "DNT, User-Agent, X-Requested-With, If-Modified-Since, Cache-Control, Content-Type, Range, Authorization"
//#define CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_MAX_AGE "1728000"

#define CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(RESPONSE) \
    RESPONSE->putHeaderIfNotExists(oatpp::web::protocol::http::Header::CORS_ORIGIN, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_ORIGIN); \
    RESPONSE->putHeaderIfNotExists(oatpp::web::protocol::http::Header::CORS_METHODS, "GET, POST, PUT, OPTIONS, DELETE"); \
    RESPONSE->putOrReplaceHeader(oatpp::web::protocol::http::Header::CORS_HEADERS, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_HEADERS); \
    RESPONSE->putHeaderIfNotExists(oatpp::web::protocol::http::Header::CORS_MAX_AGE, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_MAX_AGE);

#define  STATEMENT_POST(API,FUNCNAME,INPUT_STRUCT,RETURN_STRUCT,SUMARY, DESC ) \
ADD_CORS(FUNCNAME, SettingsConfig::getInstance().gaeactor_hub_manager_connect_url(), "GET, POST, OPTIONS")\
    ENDPOINT_INFO(FUNCNAME) {\
        info->summary = SUMARY;\
        info->description = DESC;\
        info->addConsumes<Object<INPUT_STRUCT>>("application/json");\
        info->addResponse<Object<RETURN_STRUCT>>(Status::CODE_200, "application/json");\
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");\
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");\
}\
    ENDPOINT_ASYNC("POST", API, FUNCNAME) {\
        ENDPOINT_ASYNC_INIT(FUNCNAME)\
        Action act() override {\
        auto headers = request->getHeaders();\
            headers.put(oatpp::web::protocol::http::Header::CORS_ORIGIN, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_ORIGIN);\
            headers.put(oatpp::web::protocol::http::Header::CORS_HEADERS, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_HEADERS);\
            headers.put(oatpp::web::protocol::http::Header::CORS_METHODS, "GET, POST, PUT, DELETE, OPTIONS");\
            headers.put(oatpp::web::protocol::http::Header::CORS_MAX_AGE, OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY_DEFAULT_MAX_AGE);\
                              return request->readBodyToDtoAsync<oatpp::Object<INPUT_STRUCT>>(controller->getDefaultObjectMapper()).callbackTo(&FUNCNAME::returnResponse);\
}\
    Action returnResponse(const oatpp::Object<INPUT_STRUCT>& userDto) {\
        auto response = controller->createDtoResponse(Status::CODE_200, controller->m_agentService.FUNCNAME(userDto));\
        CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response) \
        return _return(response);\
}\
};


#define  STATEMENT_GET(API,FUNCNAME,RETURN_STRUCT,SUMARY, DESC) \
ADD_CORS(FUNCNAME, SettingsConfig::getInstance().gaeactor_hub_manager_connect_url(), "GET, POST, OPTIONS")\
    ENDPOINT_INFO(FUNCNAME) {\
        info->summary = SUMARY;\
        info->description = DESC;\
        info->addResponse<Object<RETURN_STRUCT>>(Status::CODE_200, "application/json");\
        info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");\
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");\
}\
    ENDPOINT_ASYNC("GET", API, FUNCNAME) {\
        ENDPOINT_ASYNC_INIT(FUNCNAME)\
        Action act() override {\
                              auto response = controller->createDtoResponse(Status::CODE_200, controller->m_agentService.FUNCNAME());\
    CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response) \
    return _return(response);\
}\
};

/**
 * User REST controller.
 */
class AgentController : public oatpp::web::server::api::ApiController {
private:
    typedef AgentController __ControllerType;
private:
    AgentService m_agentService;
public:
  AgentController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    : oatpp::web::server::api::ApiController(objectMapper)
  {}

public:

  static std::shared_ptr<AgentController> createShared(
    OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper) // Inject objectMapper component here as default parameter
  ){
    return std::make_shared<AgentController>(objectMapper);
  }
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "SensingAgentQueryRunning", inputSensingAgentQuery, SensingQueryRunningDto, sensingInfosDto, "查询指定agent的感知域发现目标的信息", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AttachAgentQueryRunning", inputAgentAttachQuery, AgentAttachQueryRunningDto, AgentAttachParentInfosDto, "获取agent间关联关系", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentsAttachRelationQueryRunning", inputAgentsAttachRelationQuery, AgentAttachQueryRunningDto, AgentsRelationInfo, "获取agent间关联关系", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentsCollaborateRelationQueryRunning", inputAgentsCollaborateRelationQuery, AgentAttachQueryRunningDto, AgentsRelationInfo, "获取agent间关联关系", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "TargetAgentQueryRunning", inputTargetAgentQuery, TargetQueryRunningDto, targetInfosDto, "依据Target查询handleid", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "ModsigAgentQueryRunning", inputModsigAgentQuery, ModsigQueryRunningDto, modsigInfosDto, "依据Mosig查询handleid", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "TargetModsigAgentQueryRunning", inputTargetModsigAgentQuery, TargetModsigQueryRunningDto, targetInfosDto, "依据Target和Mosig查询handleid", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "setTargetModsigHandleAgents", inputTargetModsigHandleAgents, TargetModsigHandleAgentsDto, TargetModsigHandleAgentsReturnDto, "设置指定的Target和Mosig 的 handle列表", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "setHandleAgents", inputHandleAgents, HandleAgentsDto, HandleAgentsReturnDto, "设置指定的handleid 的 handle列表", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "checkActionScript", inputCheckActionScript, Agent_axns_Dto, Agent_axns_return_Dto, "检查脚本", "Input To Exec");
  STATEMENT_POST( "checkOODAScript", inputCheckOODAScript, Agent_oodas_Dto, Agent_oodas_return_Dto, "检查脚本", "Input To Exec");
  STATEMENT_POST( "checkRoutePath", inputCheckRoutePath, GeoJson_linestring_Dto, GeoJson_Return_Dto, "检查脚本", "Input To Exec");
  STATEMENT_POST( "ImportHgtData", importHgtData, HgtImportDto, HgtImportReturnDto, "导入HGT高程数据", "Import HGT file or directory path into environment service");
  STATEMENT_POST( "RemoveHgtData", removeHgtData, HgtRemoveDto, HgtRemoveReturnDto, "移除HGT高程数据", "Remove HGT data by path, tile name, or latitude/longitude");
  STATEMENT_POST( "QueryHgtData", queryHgtData, HgtQueryDto, HgtQueryReturnDto, "按经纬度查询HGT高程", "Query elevation by latitude and longitude; returns missing-file message when the corresponding HGT tile is unavailable");
  STATEMENT_GET( "/ListHgtData", listHgtData, HgtListReturnDto, "查看HGT高程数据加载状态", "List all HGT files under the mounted path and the subset currently loaded in memory");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "clearHandleAgents", clearHandleAgents, ClearHandleAgentsDto, HandleAgentsReturnDto, "清理指定的handleid 的 handle列表", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "setRunningMode", inputRunningMode, RunningModeSetttingsDto, RunningModeSetttingsDto, "设置仿真运行模式参数", "<h1>Input To Set</h1>"
                                                                                                                                         "<p>"
                                                                                                                                         "<li>transposdata:传输位置数据</li>"
                                                                                                                                         "<li>transposdatapoi:传输兴趣点数据</li>"
                                                                                                                                         "<li>transsensordata:传输感知域数据</li>"
                                                                                                                                         "<li>transeventdata:传输事件数据</li>"
                                                                                                                                         "<li>recordrecivedata:记录接收到的http数据</li>"
                                                                                                                                         "<li>createbyruntimedata:接收到运行样式后创建实例运行</li>"
                                                                                                                                         "<li>experimentautostart:接收到实验修改数据后自动创建实例运行</li>"
                                                                                                                                         "<li>dealupdateevent:处理更新事件</li>"
                                                                                                                                         "<li>dealsensingfilter:启用感知域过滤</li>"
                                                                                                                                         "<li>dealeventorder:启动事件按时序处理</li>"
                                                                                                                                         "<li>clearoldsensingforce:启用感知域更新之后强制清理历史感知域</li>"
                                                                                                                                         "<li>runningparallel:启用并行运行模式</li>"
                                                                                                                                         "<li>mode939:启用机场过站仿真</li>"
                                                                                                                                         "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "progressCtrl", inputSimulationCtrl, simulationCtrlDto, simulationCtrlReturnDto, "设置仿真状态或速度","<h1>Input To Set</h1>"
                                                                                                                     "<p>"
                                                                                                                     "<h1>ctrltype</h1>"
                                                                                                                     "<li>prgctrl:设置仿真速度</li>"
                                                                                                                     "<li>processctrl:设置仿真状态</li>"
                                                                                                                     "</p>"
                                                                                                                     "<p>"
                                                                                                                     "<h1>ctrlparam</h1>"
                                                                                                                     "<li>prgctrl:设置仿真速度"
                                                                                                                        "<li>[0.0-100.0]</li>"
                                                                                                                     "</li>"
                                                                                                                     "<li>processctrl:设置仿真状态"
                                                                                                                        "<li>start:启动</li>"
                                                                                                                        "<li>pause:暂停</li>"
                                                                                                                        "<li>resume:继续</li>"
                                                                                                                        "<li>stop:终止</li>"
                                                                                                                     "</li>"
                                                                                                                     "</p>");

  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "progressReviewCtrl", inputSimulationReviewCtrl, simulationCtrlDto, simulationCtrlReturnDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_POST( "simulationReview", inputSimulationReviewData, simulationReviewDataDto, simulationReviewDataDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "recordCtrl", inputRecordCtrl, recordCtrlDto, recordCtrlDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");

  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getSensingInfos", outputSensingInfos, sensingInfosDto, "获取所有agent的感知域发现目标的信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getTargetInfos", outputTargetInfos, targetInfosDto, "依据Target返回目标信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getModsigInfos", outputModsigInfos, modsigInfosDto, "依据Modsig返回目标信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getHandleInfos", outputHandleInfos, handleInfosDto, "依据Handle返回目标信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getPlugins", outputPlugins, pluginsDto, "获取插件信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getFreqHoppingPlugins", outputFreqHoppingPlugins, pluginsItemDto, "获取FreqHopping插件信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getRunningMode", outputRunningMode, RunningModeSetttingsDto, "获取仿真运行模式参数","<h1>Output</h1>"
                                                                                                    "<p>"
                                                                                                    "<li>transposdata:传输位置数据</li>"
                                                                                                    "<li>transposdatapoi:传输兴趣点数据</li>"
                                                                                                    "<li>transsensordata:传输感知域数据</li>"
                                                                                                    "<li>transeventdata:传输事件数据</li>"
                                                                                                    "<li>recordrecivedata:记录接收到的http数据</li>"
                                                                                                    "<li>createbyruntimedata:接收到运行样式后创建实例运行</li>"
                                                                                                    "<li>experimentautostart:接收到实验修改数据后自动创建实例运行</li>"
                                                                                                    "<li>dealupdateevent:处理更新事件</li>"
                                                                                                    "<li>dealsensingfilter:启用感知域过滤</li>"
                                                                                                    "<li>dealeventorder:启动事件按时序处理</li>"
                                                                                                    "<li>clearoldsensingforce:启用感知域更新之后强制清理历史感知域</li>"
                                                                                                    "<li>runningparallel:启用并行运行模式</li>"
                                                                                                    "<li>mode939:启用机场过站仿真</li>"
                                                                                                    "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getProcessCtrl", outputSimulationCtrl, simulationCtrlReturnDto, "获取仿真状态","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getPrgCtrl", outputSimulationProcessCtrl, simulationCtrlReturnDto, "获取仿真速度","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getStepIntervalCtrl", outputSimulationStepCtrl, simulationCtrlReturnDto, "获取仿真步长","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getGroupStatus", outputGroupStatus, groupStatusReturnDto, "获取组运状态", "<h1>Output</h1><p>"
                                                                                            "<h1>status</h1>"
                                                                                            "<li>pending:仿真尚未准备就绪</li>"
                                                                                            "<li>ready:仿真准备就绪</li>"
                                                                                            "<li>finished:仿真结束</li>"
                                                                                            "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getSimulationReviewRange", outputSimulationReviewRange, simulationReviewRangeDto,"Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_GET( "/getReviewPrgCtrl", outputSimulationProcessReviewCtrl, simulationCtrlReturnDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_GET( "/getReviewProcessCtrl", outputSimulationReviewCtrl, simulationCtrlReturnDto,"Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_GET( "/getSimReviewParamCtrl", outputSimReviewParamCtrl, simparamDto,"Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getRecordCtrl", outputRecordCtrl, recordCtrlDto,"Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_GET( "/getsimreview", outputSimulationReview, simulationReviewReturnDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");
  STATEMENT_GET( "/getlogdir", outputLogDir, logDirReturnDto, "Input Agent Query Running", "<h1>Input</h1><p>agentsId: the list of the Agents's id to query running status</p><h1>Return</h1><p>the context of SensingInfos</p>");

  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

  void setDataCallback(http_receive_callback func)
  {
    m_agentService.setDataCallback(func);
  }
};

#include OATPP_CODEGEN_END(ApiController) //<- End Codegen

#endif /* AGENT_CONTROLLER_H */
