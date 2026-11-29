#ifndef AGENT_CONTROLLER_H
#define AGENT_CONTROLLER_H

#include "../service/AgentService.hpp"
#include "../dto/StatusDto.hpp"

#include "oatpp/web/server/api/ApiController.hpp"
#include <QJsonDocument>
#include <QJsonObject>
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


#define  STATEMENT_POST(API,FUNCNAME,INPUT_STRUCT,RETURN_STRUCT,SUMARY, DESC) \
ADD_CORS(FUNCNAME, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")\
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


#define  STATEMENT_POST_AUTH(API,FUNCNAME,INPUT_STRUCT,RETURN_STRUCT,SUMARY, DESC) \
ADD_CORS(FUNCNAME, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")\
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
        try { \
        auto response = controller->createDtoResponse(Status::CODE_200, controller->m_agentService.FUNCNAME(userDto, request->getHeader("Authorization")));\
                CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response) \
        return _return(response); \
        } catch (const std::exception& error) { \
            const auto body = QJsonDocument(QJsonObject{{"code", QString::fromUtf8(error.what())}}).toJson(QJsonDocument::Compact); \
            return _return(controller->createResponse(Status::CODE_409, body.constData())); \
        }\
}\
};


#define  STATEMENT_GET(API,FUNCNAME,RETURN_STRUCT,SUMARY, DESC) \
ADD_CORS(FUNCNAME, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")\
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
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentData", inputAgentData, AgentListDto, AgentListDto, "输入agentdata", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "RuntimeData", inputRuntimeData, RuntimeDto, RuntimeReturnDto, "输入patterndata", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "ExperimentConfig", inputExperimentConfig, ExperimentConfigDto, ExperimentReturnDto, "输入实验修改数据", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "DoctrinesConfig", inputDoctrinesConfig, DoctrinesConfigDto, DoctrinesConfigDto, "输入条令数据", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "ExperimentStart", inputExperimentStart, ExperimentStartDto, ExperimentReturnDto, "输入实验数据启动项", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "FormationsData", inputFormationsData, FormationsListDto, FormationsListDto, "输入编队初始化数据", "Input To Set");
  ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "ExperimentData", inputExperimentDataQuery, ExperimentStartDto, ExperimentDataReturnDto, "输入实验数据指纹查询", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentAction", inputAgentAction, ActionDto, ActionReturnDto, "输入动作指令", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentInfoTrans", inputAgentInfoTrans, TransDto, TransReturnDto, "输入信息传输指令", "Input To Set");
  STATEMENT_POST( "AgentInfoTransTarget", inputAgentInfoTransTarget, TransTargetDto, TransTargetReturnDto, "输入目标信息传输指令", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentQueryRunning", inputAgentQueryRunning, AgentQueryRunningDto, AgentQueryStatusDto, "查询指定的agent信息", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentOperate", inputAgentOperate, AgentOperateDto, AgentOperateReturnDto, "输入agent操作", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentRuntimeQuery", inputAgentRuntimeQuery, AgentRuntimeQueryDto, AgentRuntimeQueryReturnDto, "查询指定的运行样式信息", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentFormationsQuery", inputAgentsFormationsQuery, AgentsFormationsQueryDto, AgentsFormationsDto, "查询指定agent所属的编队信息", "<h1>Input To Query</h1>"
                                                                                                                                                              "<p>"
                                                                                                                                                              "<li>agentids:实体agent id 列表</li>"
                                                                                                                                                              "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "FormationsQuery", inputFormationsQuery, FormationQueryDto, FormationsListDto, "查询指定的编队信息", "<h1>Input To Query</h1>"
                                                                                                                               "<p>"
                                                                                                                               "<h1>formationsigs</h1>"
                                                                                                                               "<li>formationqueryinfo:查询内容"
                                                                                                                               "</li>"
                                                                                                                               "<li>formationquerytype:查询类型"
                                                                                                                               "<li>sig:formationqueryinfo为 formationsig</li>"
                                                                                                                               "<li>code:formationqueryinfo为 formationcode</li>"
                                                                                                                               "</li>"
                                                                                                                               "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "FormationsAgentsSet", inputFormationsAgentsSet, FormationsAgentsChangeDto, FormationsAgentsChangeDto, "设置指定的编队信息", "<h1>Input To Set</h1>"
                                                                                                                                                       "<p>"
                                                                                                                                                       "<h1>formationstr</h1>"
                                                                                                                                                       "<li>formationstr:查询内容"
                                                                                                                                                       "</li>"
                                                                                                                                                       "</p>"
                                                                                                                                                       "<p>"
                                                                                                                                                       "<h1>formationcode</h1>"
                                                                                                                                                       "<li>formationcode:查询内容"
                                                                                                                                                       "</li>"
                                                                                                                                                       "</p>"
                                                                                                                                                       "<p>"
                                                                                                                                                       "<h1>agentid</h1>"
                                                                                                                                                       "<li>agentid:实例agentid"
                                                                                                                                                       "</li>"
                                                                                                                                                       "</p>"
                                                                                                                                                       "<p>"
                                                                                                                                                       "<h1>operate</h1>"
                                                                                                                                                       "<li>操作类型:查询内容"
                                                                                                                                                       "<li>moveto_sig: 移动指定实例到指定编队 formationstr 为 formationsig</li>"
                                                                                                                                                       "<li>removefrom_sig: 从指定编队移除指定实例 formationstr 为 formationsig</li>"
                                                                                                                                                       "<li>moveto_code: 移动指定实例到指定编队 formationstr 为 formationcode</li>"
                                                                                                                                                       "<li>removefrom_code: 从指定编队移除指定实例 formationstr 为 formationcode</li>"
                                                                                                                                                      "<li>append_formation: 依据 formationstr和 formationcode 新增编队  formationstr 为 formationsig，</li>"
                                                                                                                                                      "<li>remove_formation_by_sig: 移除指定编队 formationstr 为 formationsig</li>"
                                                                                                                                                      "<li>remove_formation_by_code: 移除指定编队 formationstr 为 formationcode</li>"
                                                                                                                                                       "</li>"
                                                                                                                                                       "</p>"
                                                                                                                                                      "<p>"
                                                                                                                                                      "<h1>benableautocreatefromation</h1>"
                                                                                                                                                      "<li>benableautocreatefromation: 移动指定实例到指定编队 ，编队不存在 自动创建"
                                                                                                                                                      "</li>"
                                                                                                                                                      "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "FormationsAgentsQuery", inputFormationsAgentsQuery, FormationQueryDto, FormationAgentsDto, "查询指定的编队所属agent信息", "<h1>Input To Query</h1>"
                                                                                                                                                       "<p>"
                                                                                                                                                       "<h1>formationsigs</h1>"
                                                                                                                                                       "<li>formationqueryinfo:查询内容"
                                                                                                                                                       "</li>"
                                                                                                                                                       "<li>formationquerytype:查询类型"
                                                                                                                                                       "<li>sig: formationqueryinfo为 formationsig</li>"
                                                                                                                                                       "<li>code: formationqueryinfo为 formationcode</li>"
                                                                                                                                                       "</li>"
                                                                                                                                                       "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "SensingMediaQuery", inputSensingMediaQuery, SeningMediaQueryStatusDto, SeningMediaQueryStatusReturnDto, "查询指定的感知域信息", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "EventsPageQuery", inputEventsPageQuery, EventsPageQueryDto, EventsPageQueryReturnDto, "事件查询", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "EdgeInfosQuery", inputEdgeInfosQuery, EdgeInfosQueryDto, EdgeInfosQueryReturnDto, "边查询", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "AgentToAgentPathQuery", inputAgentToAgentPathQuery, EdgeInfosPathQueryDto, EdgeInfosPathQueryReturnDto, "可达路径查询", "Input To Query");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "RunningSpeed", inputRunningSpeed, RunningSpeedDto, RunningSpeedDto, "设置仿真状态或速度", "<h1>Input To Set</h1>"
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
  STATEMENT_POST( "PoiCmd", inputPoiCmd, PoiCmdDto, PoiCmdDto, "输入兴趣点操作", "Input To Set");

  STATEMENT_POST( "PoiCmdRSA", inputPoiCmdRSA, PoiCmdRSADto, PoiCmdDto, "输入兴趣点操作RSA", "Input To Set");

  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "setAgentsDt", inputAgentsDt, AgentsDtDto, AgentsDtDto, "输入agent dt设置操作", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "requestAgentSensingmediaInfo", inputAgentSensingmedia, AgentSensingmeidaDto, AgentSensingmeidaReturnDto, "输入agent dt设置操作", "Input To Set");

  STATEMENT_POST("setScriptVersion", inputScriptVersion, ScriptVersionDto, ScriptVersionDto, "输入脚本语言版本", "Input To Set");

  STATEMENT_POST("updateScriptContent", updateScriptContent, ScriptContentDto, ScriptContentDto, "输入更新指定脚本内容", "<h1>Input To Set</h1>"
                                                                                                                     "<p>"
                                                                                                                     "<h1>agentId</h1>"
                                                                                                                     "<li>agentId:实例id"
                                                                                                                    "</p>"
                                                                                                                      "<p>"
                                                                                                                      "<h1>scriptId</h1>"
                                                                                                                      "<li>scriptId:脚本id【action_xxx/ooda_xxx/...】"
                                                                                                                      "</p>"
                                                                                                                      "<p>"
                                                                                                                      "<h1>scriptActivated</h1>"
                                                                                                                      "<li>scriptActivated:脚本激活"
                                                                                                                      "</p>"
                                                                                                                      "<p>"
                                                                                                                      "<h1>scriptContent</h1>"
                                                                                                                      "<li>scriptContent:更新的脚本内容"
                                                                                                                      "</p>");


  STATEMENT_POST("setScriptDebugMode", inputScriptDebug, ScriptDebugDto, ScriptDebugDto, "输入更新指定脚本调试模式", "<h1>Input To Set</h1>"
                                                                                                                     "<p>"
                                                                                                                     "<h1>scriptDebugPrintMode</h1>"
                                                                                                                     "<li>scriptDebugPrintMode:设置脚本打印输出模式"
                                                                                                                     "<li>0:禁用打印</li>"
                                                                                                                     "<li>0x01:打印结果输出到控制台</li>"
                                                                                                                     "<li>0x02:打印结果输出到网络</li>"
                                                                                                                     "<li>0x04:打印结果输出到日志文件</li>"
                                                                                                                     "</li>"
                                                                                                                     "</p>");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

  STATEMENT_POST("getScriptContent", outputScriptContent, ScriptContentDto, ScriptContentDto, "输出脚本内容", "Input To Set");

  STATEMENT_GET("/getScriptVersion", outputScriptVersion, ScriptVersionDto, "输出脚本语言版本", "Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getAgentsDt", outputAgentsDt, AgentsDtDto, "输出已加载agent agent dt","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/AgentLoadedInstances", outputAgentLoadedInstancesData, AgentsLoadedInstancesDto, "输出已加载agent 实例采用的运行样式信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/LoadedExperimentConfigs", outputLoadedExperimentConfigs, LoadedExperimentConfigsDto, "输出实验数据加载的生成实例使用的【agentdata/运行样式信息】","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/PatternAgentsLoadedInstances", outputPatternLoadedInstancesData, patternAgentsLoadedInstancesDto, "输出运行样式加载的agent 实例的简要信息","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/AgentLoadedInfos", outputAgentLoadedInfosData, AgentsLoadedInfosDto, "输出已加载agent 实使用的实验数据及生成实例使用的【agentdata/运行样式信息】","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getRunningSpeed", outputRunningSpeed, RunningSpeedDto, "获取仿真速度","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getEventsNum", outputEventsNum, EventsNumDto, "获取事件数量","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getAgentActionMetrics", outputAgentActionMetrics, AgentActionMetricsDto, "Get agent action metrics", "Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getAttachAgents", outputAttachAgents, AttachAgentsDto, "获取父子级关联关系","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getFormations", outputFormations, FormationsListDto, "获取编队数据","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/getEdgeInfos", outputEdgeInfos, EdgeInfosDto, "获取边数据","Output");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  //  Runtime Agent HTTP Endpoints (新增)
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET("/AgentRuntimeState", outputAgentRuntimeState, AgentRuntimeStateListDto,
    "Get live runtime state for all running agents", "Returns position, attitude, speed for all running agents");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET("/AgentRuntimeEvents", outputAgentRuntimeEvents, AgentRuntimeEventListDto,
    "Get recent timeline events", "Returns recent OODA/timeline events");

  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  //  Runtime-agent executor command protocol (GAEA-823)
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET("/AgentExecutors", outputAgentExecutors, AgentExecutorCatalogDto,
    "Get runtime-agent executor catalog", "Returns available runtime-agent executor catalog entries");

  ADD_CORS(outputAgentExecutorContract, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")
  ENDPOINT_INFO(outputAgentExecutorContract) {
      info->summary = "Get runtime-agent executor contract";
      info->description = "Returns the canonical contract for a runtime-agent executor";
      info->pathParams.add("executorId", String::Class::getType());
      info->addResponse<Object<AgentExecutorContractDto>>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
  }
  ENDPOINT_ASYNC("GET", "/AgentExecutors/{executorId}/contract", outputAgentExecutorContract) {
      ENDPOINT_ASYNC_INIT(outputAgentExecutorContract)
      Action act() override {
          auto executorId = request->getPathVariable("executorId");
          auto response = controller->createDtoResponse(
              Status::CODE_200,
              controller->m_agentService.outputAgentExecutorContract(executorId));
          CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response)
          return _return(response);
      }
  };

  STATEMENT_POST_AUTH("RuntimeControl", inputRuntimeControl, RuntimeControlDto, RuntimeControlDto, "Manage runtime controller", "Admin only");
  STATEMENT_GET("/RuntimeCapabilities", outputRuntimeCapabilities, RuntimeControlDto, "Runtime guard capabilities", "V1 scope and clock");

  ADD_CORS(outputRuntimeObservation, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")
  ENDPOINT_INFO(outputRuntimeObservation) {
      info->summary = "Get faction-scoped live runtime observation";
      info->description = "Returns only controlled or engine-observed entities for the authenticated runtime faction";
      info->addResponse<Object<RuntimeControlDto>>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_409, "application/json");
  }
  ENDPOINT_ASYNC("GET", "/RuntimeObservation", outputRuntimeObservation) {
      ENDPOINT_ASYNC_INIT(outputRuntimeObservation)
      Action act() override {
          try {
              auto response = controller->createDtoResponse(Status::CODE_200,
                  controller->m_agentService.outputRuntimeObservation(request->getHeader("Authorization")));
              CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response)
              return _return(response);
          } catch (const std::exception& error) {
              const auto body = QJsonDocument(QJsonObject{{"code", QString::fromUtf8(error.what())}}).toJson(QJsonDocument::Compact);
              return _return(controller->createResponse(Status::CODE_409, body.constData()));
          }
      }
  };

  ADD_CORS(outputRuntimeEvents, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")
  ENDPOINT_INFO(outputRuntimeEvents) {
      info->summary = "Replay faction-scoped runtime events";
      info->description = "Returns durable ordered engine events after an opaque sequence cursor";
      info->queryParams.add<String>("after");
      info->queryParams.add<Int32>("limit");
      info->addResponse<Object<RuntimeControlDto>>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_409, "application/json");
  }
  ENDPOINT_ASYNC("GET", "/RuntimeEvents", outputRuntimeEvents) {
      ENDPOINT_ASYNC_INIT(outputRuntimeEvents)
      Action act() override {
          try {
              auto response = controller->createDtoResponse(Status::CODE_200,
                  controller->m_agentService.outputRuntimeEvents(request->getQueryParameter("after"),
                      request->getQueryParameter("limit"),
                      request->getHeader("Authorization")));
              CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response)
              return _return(response);
          } catch (const std::exception& error) {
              const auto body = QJsonDocument(QJsonObject{{"code", QString::fromUtf8(error.what())}}).toJson(QJsonDocument::Compact);
              return _return(controller->createResponse(Status::CODE_409, body.constData()));
          }
      }
  };

  STATEMENT_POST_AUTH("AgentCommand/validate", inputAgentCommandValidate, AgentCommandDto, AgentCommandValidateReturnDto,
    "Validate runtime-agent command", "Validates canonical runtime-agent command params without dispatching");

  STATEMENT_POST_AUTH("AgentCommand", inputAgentCommand, AgentCommandDto, AgentCommandStatusDto,
    "Submit runtime-agent command", "Submits a canonical runtime-agent command and returns accepted state");

  ADD_CORS(outputAgentCommandStatus, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")
  ENDPOINT_INFO(outputAgentCommandStatus) {
      info->summary = "Get runtime-agent command status";
      info->description = "Returns the latest status for a runtime-agent command";
      info->pathParams.add("commandId", String::Class::getType());
      info->addResponse<Object<AgentCommandStatusDto>>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
  }
  ENDPOINT_ASYNC("GET", "/AgentCommand/{commandId}", outputAgentCommandStatus) {
      ENDPOINT_ASYNC_INIT(outputAgentCommandStatus)
      Action act() override {
          auto commandId = request->getPathVariable("commandId");
          auto response = controller->createDtoResponse(
              Status::CODE_200,
              controller->m_agentService.outputAgentCommandStatus(commandId, request->getHeader("Authorization")));
          CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response)
          return _return(response);
      }
  };

  ADD_CORS(outputAgentCommandEvents, SettingsConfig::getInstance().gaeactor_hub_connect_url(), "GET, POST, OPTIONS")
  ENDPOINT_INFO(outputAgentCommandEvents) {
      info->summary = "Get runtime-agent command events";
      info->description = "Returns status timeline events for a runtime-agent command";
      info->pathParams.add("commandId", String::Class::getType());
      info->addResponse<Object<AgentCommandEventsDto>>(Status::CODE_200, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_404, "application/json");
      info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
  }
  ENDPOINT_ASYNC("GET", "/AgentCommand/{commandId}/events", outputAgentCommandEvents) {
      ENDPOINT_ASYNC_INIT(outputAgentCommandEvents)
      Action act() override {
          auto commandId = request->getPathVariable("commandId");
          auto response = controller->createDtoResponse(
              Status::CODE_200,
              controller->m_agentService.outputAgentCommandEvents(commandId, request->getHeader("Authorization")));
          CUSTOM_OATPP_MACRO_API_CONTROLLER_ADD_CORS_BODY(response)
          return _return(response);
      }
  };

  STATEMENT_POST( "InputWeatherCustom", inputWeatherCustom, WeatherCustomDto, WeatherCustomReturnDto, "输入自定义气象数据写入环境服务", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "InputBuildingCustom", inputBuildingCustom, BuildingCustomDto, BuildingCustomReturnDto, "Input custom building data and persist to environment service", "Input To Set");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "ImportHgtData", importHgtData, HgtImportDto, HgtImportReturnDto, "导入HGT高程数据", "Import HGT file or directory path into environment service");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "RemoveHgtData", removeHgtData, HgtRemoveDto, HgtRemoveReturnDto, "移除HGT高程数据", "Remove HGT data by path, tile name, or latitude/longitude");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_POST( "QueryHgtData", queryHgtData, HgtQueryDto, HgtQueryReturnDto, "按经纬度查询HGT高程", "Query elevation by latitude and longitude; returns missing-file message when the corresponding HGT tile is unavailable");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  STATEMENT_GET( "/ListHgtData", listHgtData, HgtListReturnDto, "查看HGT高程数据加载状态", "List all HGT files under the mounted path and the subset currently loaded in memory");
  /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
  void setDataCallback(http_receive_callback func)
  {
    m_agentService.setDataCallback(func);
  }
};

#include OATPP_CODEGEN_END(ApiController) //<- End Codegen

#endif /* AGENT_CONTROLLER_H */
