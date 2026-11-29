package com.gaea.service.agent;

import com.gaea.agent.pojo.AgentCommit;

/**
 * The interface Agent commit service.
 */
public interface AgentCommitService {
    AgentCommit saveAgentCommit(AgentCommit commit);

    AgentCommit getCommitByAgentKey(String agentKey);
}
