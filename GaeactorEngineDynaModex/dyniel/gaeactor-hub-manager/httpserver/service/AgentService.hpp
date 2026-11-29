
#ifndef AGENT_SERVICE_HPP
#define AGENT_SERVICE_HPP

#include "../dto/AgentDto.hpp"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#include "GaeaComm.h"
namespace oatpp {
namespace parser {
namespace json {
namespace mapping {

class ObjectMapper;
}
}
}
}
class AgentService
{
public:
    AgentService();
    ~AgentService();
private:
    typedef oatpp::web::protocol::http::Status Status;
public:

    oatpp::Object<RunningModeSetttingsDto> outputRunningMode();
    oatpp::Object<RunningModeSetttingsDto> inputRunningMode(const oatpp::Object<RunningModeSetttingsDto>& dto);

    oatpp::Object<pluginsItemDto> outputFreqHoppingPlugins();

    oatpp::Object<pluginsDto> outputPlugins();
    oatpp::Object<sensingInfosDto> outputSensingInfos();
    oatpp::Object<sensingInfosDto> inputSensingAgentQuery(const oatpp::Object<SensingQueryRunningDto>& dto);
    oatpp::Object<AgentAttachParentInfosDto> inputAgentAttachQuery(const oatpp::Object<AgentAttachQueryRunningDto>& dto);
    oatpp::Object<AgentsRelationInfo> inputAgentsAttachRelationQuery(const oatpp::Object<AgentAttachQueryRunningDto>& dto);
    oatpp::Object<AgentsRelationInfo> inputAgentsCollaborateRelationQuery(const oatpp::Object<AgentAttachQueryRunningDto>& dto);

    oatpp::Object<targetInfosDto> outputTargetInfos();
    oatpp::Object<targetInfosDto> inputTargetAgentQuery(const oatpp::Object<TargetQueryRunningDto>& dto);

    oatpp::Object<modsigInfosDto> outputModsigInfos();
    oatpp::Object<modsigInfosDto> inputModsigAgentQuery(const oatpp::Object<ModsigQueryRunningDto>& dto);

    oatpp::Object<targetInfosDto> inputTargetModsigAgentQuery(const oatpp::Object<TargetModsigQueryRunningDto>& dto);


    oatpp::Object<handleInfosDto> outputHandleInfos();
    oatpp::Object<handleInfosDto> inputHandleAgentQuery(const oatpp::Object<HandleQueryRunningDto>& dto);


    oatpp::Object<TargetModsigHandleAgentsReturnDto> inputTargetModsigHandleAgents(const oatpp::Object<TargetModsigHandleAgentsDto>& dto);
    oatpp::Object<HandleAgentsReturnDto> inputHandleAgents(const oatpp::Object<HandleAgentsDto>& dto);

    oatpp::Object<HandleAgentsReturnDto> clearHandleAgents(const oatpp::Object<ClearHandleAgentsDto>& dto);


    oatpp::Object<simulationCtrlReturnDto> inputSimulationCtrl(const oatpp::Object<simulationCtrlDto>& dto);
    oatpp::Object<simulationCtrlReturnDto> outputSimulationCtrl();
    oatpp::Object<simulationCtrlReturnDto> outputSimulationProcessCtrl();
    oatpp::Object<simulationCtrlReturnDto> outputSimulationStepCtrl();

    oatpp::Object<Agent_axns_return_Dto> inputCheckActionScript(const oatpp::Object<Agent_axns_Dto>& dto);


    oatpp::Object<Agent_oodas_return_Dto> inputCheckOODAScript(const oatpp::Object<Agent_oodas_Dto>& dto);

    oatpp::Object<recordCtrlDto> inputRecordCtrl(const oatpp::Object<recordCtrlDto>& dto);
    oatpp::Object<simulationCtrlReturnDto> inputSimulationReviewCtrl(const oatpp::Object<simulationCtrlDto>& dto);
    oatpp::Object<simulationReviewDataDto> inputSimulationReviewData(const oatpp::Object<simulationReviewDataDto>& dto);
    oatpp::Object<simulationReviewReturnDto> outputSimulationReview();
    oatpp::Object<simulationReviewRangeDto> outputSimulationReviewRange();
    oatpp::Object<simulationCtrlReturnDto> outputSimulationProcessReviewCtrl();
    oatpp::Object<simulationCtrlReturnDto> outputSimulationReviewCtrl();
    oatpp::Object<simparamDto> outputSimReviewParamCtrl();
    oatpp::Object<recordCtrlDto> outputRecordCtrl();

    oatpp::Object<GeoJson_Return_Dto> inputCheckRoutePath(const oatpp::Object<GeoJson_linestring_Dto>& dto);

    oatpp::Object<groupStatusReturnDto> outputGroupStatus();
    oatpp::Object<logDirReturnDto> outputLogDir();
    oatpp::Object<HgtImportReturnDto> importHgtData(const oatpp::Object<HgtImportDto>& dto);
    oatpp::Object<HgtRemoveReturnDto> removeHgtData(const oatpp::Object<HgtRemoveDto>& dto);
    oatpp::Object<HgtQueryReturnDto> queryHgtData(const oatpp::Object<HgtQueryDto>& dto);
    oatpp::Object<HgtListReturnDto> listHgtData();

private:
    QJsonArray getSensingConnectiones(const std::vector<uint64_t> &queryagentids = std::vector<uint64_t>());
    QJsonArray getTargetIndexTargetInfos(const std::vector<uint64_t> &querytargetindx = std::vector<uint64_t>(), const std::vector<uint64_t> &querymodsig = std::vector<uint64_t>());
    QJsonArray getModsigTargetInfos(const std::vector<uint64_t> &querytargetindx = std::vector<uint64_t>(), const std::vector<uint64_t> &querymodsig = std::vector<uint64_t>());
    QJsonArray getHandleInfos(const std::vector<TARGETHANDING_KEY> &querytargethandingids = std::vector<TARGETHANDING_KEY>());
public:
    void setDataCallback(http_receive_callback func);
private:
    http_receive_callback m_httpreceive_callback;
    std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> m_jsonmapper;
};


#endif //AGENT_SERVICE_HPP
