package com.gaea.service.plugin;


import com.gaea.agent.pojo.Agent;

/**
 * The interface Model plugin service.
 */
public interface ModelPluginService {
    /**
     * Save agent agent.
     *
     * @param agent the agent
     * @return the agent
     */
    public Agent saveAgent(Agent agent);
}
