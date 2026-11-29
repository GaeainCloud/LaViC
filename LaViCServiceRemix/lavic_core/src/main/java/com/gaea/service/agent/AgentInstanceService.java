package com.gaea.service.agent;



import com.gaea.agent.dto.DoctrineDto;
import com.gaea.agent.pojo.Agent;
import com.gaea.agentinst.dto.InstanceInfo;
import com.gaea.agentinst.dto.InstanceOODA;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.doe.dto.VarPath;
import org.springframework.data.domain.Page;

import java.util.List;
import java.util.Map;
import java.util.Set;


/**
 * @Description: 实例服务接口
 * @Author: lrr
 * @Date: 2024 /1/19 17:18
 */
public interface AgentInstanceService {

    AgentInstance save(AgentInstance instance);

    AgentInstance getAgentInstById(String agentId);

    Page<AgentInstance> getAllInstance(String pageNum, String pageSize, String campSig, String userId, String agentInstName, String findUserId, String agentType);

    AgentRunningPattern getPatternByAgentId(String agentId);

    boolean isIdExists(String agentId);

    List<AgentInstance> getInstanceByAgentKey(String agentKey);

    List<AgentInstance> getAgentInstByParentId(String agentParentId);

    List<AgentInstance> getAgentInstByParentIdWithSelf(String agentParentId);

    Long deleteAllInst();

    InstanceInfo saveAgentInstance(String agentKey, String userId);

    void updateAgentInstance(Agent agent, String userId);

    Long deleteInstanceById(String instId);

    Map<String,String> inputBatchAgentInstance(Set<AgentInstance> agentInstances, Map<String,String> agentKeyMap, String userId);

    AgentInstance updateInst(AgentInstance agentInstance);

    InstanceOODA getInstOoda(String instId1, String instId2);

    InstanceOODA getAgentOoda(String agentKey1, String agentKey2);

    AgentInstance updateDoctrineFromInst(DoctrineDto doctrineDto);

    List<VarPath> getInputVar(String agentId, String simulationId, String varType);

    InstanceInfo saveBatchAgentInstance(String agentKey, int num, String userId);

    boolean isAccess(String agentInstSig, String userId);
}
