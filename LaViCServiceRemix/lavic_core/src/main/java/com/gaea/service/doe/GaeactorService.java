package com.gaea.service.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.ActionScript;
import com.gaea.doe.dto.OodaScript;
import com.gaea.doe.gaeactor.*;

/**
 * GaeactorService
 * <p>
 * @author LRR
 * @since 2025/12/18
 */

public interface GaeactorService {

    ResponseResult sensingAgentQueryRunning(SensingAgent sensingAgent);

    ResponseResult attachAgentQueryRunning(SensingAgent sensingAgent);

    ResponseResult targetAgentQueryRunning(GaeactorTargetDto gaeactorTargetDto);

    ResponseResult setHandleAgents(GaeactorhandleAgents gaeactorhandleAgents);

    ResponseResult progressCtrl(SimulationCtrl simulationCtrl);

    ResponseResult getPrgCtrl(String recordSig);

    ResponseResult agentRuntimeState(String recordSig);

    ResponseResult checkRoutePath(GeoData geoData);

    ResponseResult agentQueryRunning(SensingAgent sensingAgent);

    ResponseResult poiCmd(PoiCmdDto poiCmdDto);

    ResponseResult eventsPageQuery(EventsPageDto eventsPageDto);

    ResponseResult flightQuery(FlightDto flightDto);

    ResponseResult agentFormationsQuery(SensingAgent sensingAgent);

    ResponseResult formationsAgentsQuery(GaeactorFormationDto formationDto);

    ResponseResult getEdgeInfos(String recordSig);

    ResponseResult agentInfoTrans(AgentTransDto agentTransDto);

    ResponseResult agentInfoTransTarget(AgentTransDto agentTransDto);

    ResponseResult requestAgentSensingmediaInfo(AgentSensingmediaInfoDto agentSensingmediaInfoDto);

    ResponseResult PoiCmdRSA(PoiCmdDto poiCmdDto);

    ResponseResult checkActionScript(ActionScript actionScript);

    ResponseResult checkOODAScript(OodaScript oodaScript);
}
