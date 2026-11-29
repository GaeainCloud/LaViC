package com.gaea.service.agent;



import com.gaea.user.pojo.Tenant;
import com.gaea.user.pojo.TenantAgent;

import java.util.List;
import java.util.Map;

/**
 * The interface Tenant agent service.
 */
public interface TenantAgentService {
    /**
     * Save tenant agent tenant agent.
     *
     * @param tenantAgent the tenant agent
     * @param gitEnable   the git enable
     * @return the tenant agent
     */
    TenantAgent saveTenantAgent(TenantAgent tenantAgent, boolean gitEnable);

    /**
     * Gets tenant agent by tenant id.
     *
     * @param tenantIds the tenant ids
     * @return the tenant agent by tenant id
     */
    List<TenantAgent> getTenantAgentByTenantId(List<String> tenantIds);


    /**
     * Gets remote all agent.
     *
     * @param agentName the agent name
     * @param userId    the user id
     * @return the remote all agent
     */
    List<TenantAgent> getRemoteAllAgent(String agentName,  String userId);

    /**
     * 根据agentKey查询租户
     * @return
     */
    List<TenantAgent> getTenantAgentByAgentKey(String agentKey);


    /**
     * 分组查询所有的TenantAgent
     * @return
     */
    Map<String, List<TenantAgent>> getAllTenantAgent();

    /**
     * 删除Agent与租户的引用关系
     * @param agentKey
     */
    void deleteAgent(String agentKey);
}
