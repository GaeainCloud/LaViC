package com.gaea.check.pojo;


import com.gaea.agent.pojo.Agent;
import com.networknt.schema.ValidationMessage;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.List;
import java.util.Set;

/**
 * The type Agent error.
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class AgentError {
    private List<Agent> agents;
    private Set<ValidationMessage> errors;
    private String agentKey;

    /**
     * Instantiates a new Agent error.
     *
     * @param agents the agents
     * @param errors the errors
     */
    public AgentError(List<Agent> agents, Set<ValidationMessage> errors) {
        this.agents = agents;
        this.errors = errors;
    }
}
