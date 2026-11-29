#ifndef AGENT_SERVICE_HPP
#define AGENT_SERVICE_HPP

#include "../dto/AgentDto.hpp"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

namespace oatpp { namespace parser { namespace json { namespace mapping {
  class ObjectMapper;
}}}}

class AgentService
{
public:
    AgentService();
    ~AgentService();
private:
    typedef oatpp::web::protocol::http::Status Status;
public:
    oatpp::Object<AgentListDto> inputAgentData(const oatpp::Object<AgentListDto>& dto);
    oatpp::Object<RuntimeReturnDto> inputRuntimeData(const oatpp::Object<RuntimeDto>& dto);
    oatpp::Object<ExperimentReturnDto> inputExperimentConfig(const oatpp::Object<ExperimentConfigDto>& dto);
    oatpp::Object<ExperimentReturnDto> inputExperimentStart(const oatpp::Object<ExperimentStartDto>& dto);

    oatpp::Object<FormationsListDto> inputFormationsData(const oatpp::Object<FormationsListDto>& dto);

    oatpp::Object<DoctrinesConfigDto> inputDoctrinesConfig(const oatpp::Object<DoctrinesConfigDto>& dto);

    oatpp::Object<ActionReturnDto> inputAgentAction(const oatpp::Object<ActionDto>& dto);
    oatpp::Object<TransReturnDto> inputAgentInfoTrans(const oatpp::Object<TransDto>& dto);
    oatpp::Object<TransTargetReturnDto> inputAgentInfoTransTarget(const oatpp::Object<TransTargetDto>& dto);
    oatpp::Object<RunningSpeedDto> inputRunningSpeed(const oatpp::Object<RunningSpeedDto>& dto);
    oatpp::Object<PoiCmdDto> inputPoiCmd(const oatpp::Object<PoiCmdDto>& dto);
    oatpp::Object<PoiCmdDto> inputPoiCmdRSA(const oatpp::Object<PoiCmdRSADto>& dto);
    oatpp::Object<AgentExecutorCatalogDto> outputAgentExecutors();
    oatpp::Object<AgentExecutorContractDto> outputAgentExecutorContract(const oatpp::String& executorId);
    oatpp::Object<RuntimeControlDto> inputRuntimeControl(const oatpp::Object<RuntimeControlDto>& dto, const oatpp::String& authorization);
    oatpp::Object<RuntimeControlDto> outputRuntimeCapabilities();
    oatpp::Object<RuntimeControlDto> outputRuntimeObservation(const oatpp::String& authorization = nullptr);
    oatpp::Object<RuntimeControlDto> outputRuntimeEvents(const oatpp::String& after, const oatpp::String& limit, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandValidateReturnDto> inputAgentCommandValidate(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandStatusDto> inputAgentCommand(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandStatusDto> outputAgentCommandStatus(const oatpp::String& commandId, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentCommandEventsDto> outputAgentCommandEvents(const oatpp::String& commandId, const oatpp::String& authorization = nullptr);
    oatpp::Object<AgentsDtDto> inputAgentsDt(const oatpp::Object<AgentsDtDto>& dto);
    oatpp::Object<AgentSensingmeidaReturnDto> inputAgentSensingmedia(const oatpp::Object<AgentSensingmeidaDto>& dto);

    oatpp::Object<ScriptVersionDto> inputScriptVersion(const oatpp::Object<ScriptVersionDto>& dto);
    oatpp::Object<ScriptContentDto> updateScriptContent(const oatpp::Object<ScriptContentDto>& dto);
    oatpp::Object<ScriptDebugDto> inputScriptDebug(const oatpp::Object<ScriptDebugDto>& dto);

    oatpp::Object<ScriptContentDto> outputScriptContent(const oatpp::Object<ScriptContentDto>& dto);
    oatpp::Object<ScriptVersionDto> outputScriptVersion();
    oatpp::Object<AgentsDtDto> outputAgentsDt();
    oatpp::Object<AgentsLoadedInfosDto> outputAgentLoadedInfosData();
    oatpp::Object<AgentsLoadedInstancesDto> outputAgentLoadedInstancesData();
    oatpp::Object<LoadedExperimentConfigsDto> outputLoadedExperimentConfigs();
    oatpp::Object<patternAgentsLoadedInstancesDto> outputPatternLoadedInstancesData();
    oatpp::Object<RunningSpeedDto> outputRunningSpeed();
    oatpp::Object<EventsNumDto> outputEventsNum();
    oatpp::Object<AgentActionMetricsDto> outputAgentActionMetrics();

    oatpp::Object<AttachAgentsDto> outputAttachAgents();

    oatpp::Object<FormationsListDto> outputFormations();

    oatpp::Object<EdgeInfosDto> outputEdgeInfos();

    // Runtime Agent endpoints (???)
    oatpp::Object<AgentRuntimeStateListDto> outputAgentRuntimeState();
    oatpp::Object<AgentRuntimeEventListDto> outputAgentRuntimeEvents();

    oatpp::Object<ExperimentDataReturnDto> inputExperimentDataQuery(const oatpp::Object<ExperimentStartDto>& dto);

    oatpp::Object<EdgeInfosQueryReturnDto> inputEdgeInfosQuery(const oatpp::Object<EdgeInfosQueryDto>& dto);

    oatpp::Object<EdgeInfosPathQueryReturnDto> inputAgentToAgentPathQuery(const oatpp::Object<EdgeInfosPathQueryDto>& dto);

    oatpp::Object<AgentsFormationsDto> inputAgentsFormationsQuery(const oatpp::Object<AgentsFormationsQueryDto>& dto);

    oatpp::Object<FormationsListDto> inputFormationsQuery(const oatpp::Object<FormationQueryDto>& dto);

    oatpp::Object<FormationAgentsDto> inputFormationsAgentsQuery(const oatpp::Object<FormationQueryDto>& dto);

    oatpp::Object<FormationsAgentsChangeDto> inputFormationsAgentsSet(const oatpp::Object<FormationsAgentsChangeDto>& dto);

    oatpp::Object<AgentQueryStatusDto> inputAgentQueryRunning(const oatpp::Object<AgentQueryRunningDto>& dto);

    oatpp::Object<AgentOperateReturnDto> inputAgentOperate(const oatpp::Object<AgentOperateDto>& dto);

    oatpp::Object<AgentRuntimeQueryReturnDto> inputAgentRuntimeQuery(const oatpp::Object<AgentRuntimeQueryDto>& dto);

    oatpp::Object<SeningMediaQueryStatusReturnDto> inputSensingMediaQuery(const oatpp::Object<SeningMediaQueryStatusDto>& dto);

    oatpp::Object<EventsPageQueryReturnDto> inputEventsPageQuery(const oatpp::Object<EventsPageQueryDto>& dto);

    oatpp::Object<WeatherCustomReturnDto> inputWeatherCustom(const oatpp::Object<WeatherCustomDto>& dto);
    oatpp::Object<BuildingCustomReturnDto> inputBuildingCustom(const oatpp::Object<BuildingCustomDto>& dto);
    oatpp::Object<HgtImportReturnDto> importHgtData(const oatpp::Object<HgtImportDto>& dto);
    oatpp::Object<HgtRemoveReturnDto> removeHgtData(const oatpp::Object<HgtRemoveDto>& dto);
    oatpp::Object<HgtQueryReturnDto> queryHgtData(const oatpp::Object<HgtQueryDto>& dto);
    oatpp::Object<HgtListReturnDto> listHgtData();

public:
    void setDataCallback(http_receive_callback func);
private:
    http_receive_callback m_httpreceive_callback;
    std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> m_jsonmapper;
};

#endif //AGENT_SERVICE_HPP
