package com.gaea.service.agent;

import com.gaea.agent.pojo.Agent;
import com.gaea.agentpattern.dto.PatternWayPointDto;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.AgentPatternDto;
import com.gaea.simulation.dto.InputSimDto;
import com.gaea.simulation.pojo.Simulation;
import io.swagger.annotations.ApiParam;
import org.springframework.web.bind.annotation.RequestParam;

import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * @description 运行样式服务接口
 * @Author lrr
 * @Date 2023 /9/7 15:28
 */
public interface AgentRunningPatternService {

    AgentRunningPattern saveAgentPattern(AgentRunningPattern agentRunningPattern,String userId);

    List<AgentRunningPattern> getAllAgentPattern();

    AgentRunningPattern getAgentPattern(String id);

    boolean deleteAgentPattern(String id);

    Map<String,String> inputBatchAgentRunningPattern(Set<AgentRunningPattern> agentRunningPatterns, Map<String,String> agentIdMap) ;

    Simulation inputAgentInstWithWps(InputSimDto inputSimInfo);

    Simulation inputFormation(InputSimDto inputSimInfo);

    Long deleteBatchAgentRunningPattern(List<String> collect);

    ResponseResult createPatternSendGaeactor(String agentId,String gaeactorUrl,String simulationSig);

    AgentRunningPattern updateWaypoint(PatternWayPointDto patternWayPointDto);

    AgentRunningPattern updateWpsActivate(String patternSig, String agentId, int wpsIndex);

    AgentRunningPattern saveWayPoint(PatternWayPointDto patternWayPointDto);

    AgentRunningPattern updateInstInPattern(AgentRunningPattern agentRunningPattern);

    void syncWaypointsAndSave(Agent agent);

    AgentRunningPattern updateAgentPattern(AgentRunningPattern agentRunningPattern);

    List<AgentRunningPattern> copyData(String userId,String simulationId);

    AgentRunningPattern updateSpeed(String patternSig, String agentId, Double speed);
}
