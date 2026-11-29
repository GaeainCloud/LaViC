package com.gaea.service.agent;

import com.gaea.agent.dto.AgentNameDto;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.AgentJetdsCode;
import com.gaea.agent.pojo.AgentVo;
import com.gaea.check.pojo.AgentError;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.AgentListDto;
import com.gaea.model.pojo.Model;
import com.gaea.user.pojo.TenantAgent;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * The interface Agent service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:13
 */
public interface AgentService {

    void tempGetAllAgent(String tenantId);

    List<Agent> getDeleteAgent(String userId);

    Agent updateAgent(Agent agent,String userId);

    Long clear(List<String> agentKeys);

    ResponseResult inputAgent(MultipartFile file, String userId) throws IOException;

//    List<Agent> inputAgent(List<Agent> agents, String userId) throws IOException;

    ResponseEntity exportAgent(List<String> agentKeys);

    String saveAgent(Agent agent,boolean isGitLab, String userId);

    Page<Agent> getAllAgent(String  campSig, String agentKwd, String pageNum, String pageSize, String userId, String findUserId,Integer agentTag,String businessType);

    Agent getAgent(String agentKey);

    AgentError checkAgent(List<String> agentKeys);

    Agent fixAgent(AgentError agentError);

    Boolean deleteAgent(String agentKey,String userId);

    Boolean getSubAgent(String agentParent, String agentChild);

    Boolean isIdExists(String agentKey);

    Map<String, Object> duplicateKwd(Agent agent);

    Map<String,String> inputBatchAgent(Set<Agent> agents,  List<String> tenantIds, String userId,String unzipUrl);


    AgentError getCheckResult(Agent agent);

    AgentListDto sendAgentToGaeactor(String agentPatternId, String gaeactorUrl) throws Exception;

    AgentListDto sendNewAgentToGaeactor(String agentId, String gaeactorUrl) throws Exception;

    Agent copyAgent(String agentKey,String userId,boolean isGitLab);

    ResponseResult getActionByCampAndAgentKey(String campId, String agentKey);


    ResponseResult isAgentExist(MultipartFile file, String userId) throws IOException;

    List<Agent> inputAndCreateAgent(MultipartFile file, String userId) throws IOException;

    Set<AgentJetdsCode> getJetdsCodeByCamp(String campKey);

    ResponseResult saveScForAgent(String agentKey, String scKey,String userId);

    void saveOrderAgent();

    Agent updateAgentModel(String agentKey, String modelKey, String userId);

    boolean isAccess(Agent agent, String userId);

    boolean isNameExist(String userId, String agentName,String agentKey);

    Map<String,List<TenantAgent>> getAllAgentName();

    AgentVo getAgentDescById(String id);

    void tempdeleteTenantAgent();
}
