package com.gaea.service.agent;


import com.gaea.user.pojo.TenantAgent;

import java.util.List;

/**
 * The interface Agent repo service.
 */
public interface AgentRepoService {

    String pushAgent(String agentKey, String userId,boolean isMerge);

    String pullAgent(String agentKey, String createUser, String userId);

    List<String> cloneAgent(List<TenantAgent> tenantAgents, String userId);
}
