package com.gaea.service.javers;

import io.swagger.annotations.ApiParam;
import org.springframework.web.bind.annotation.RequestHeader;
import org.springframework.web.bind.annotation.RequestParam;

import java.util.List;

/**
 * AgentVersionService
 * <p>
 *
 * @author LRR
 * @since 2025/4/25
 */
public interface AgentVersionService {

    void commitAgent(String userId, String agentKey);

    void compareAgent(String agentKey, long version1, long version2);

    List<Long> getAgentVersions(String agentKey);
}
