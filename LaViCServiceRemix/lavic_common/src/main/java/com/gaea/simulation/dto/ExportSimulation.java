package com.gaea.simulation.dto;


import com.gaea.agent.pojo.Agent;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.model.pojo.Model;
import com.gaea.simulation.pojo.Simulation;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Set;

/**
 * The type Export simulation.
 *
 * @author LRR
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class ExportSimulation {

    /**
     * 想定
     */
    private Simulation simulation;


    /**
     * 实例
     */
    private Set<AgentInstance> agentInstances;


    /**
     * 运行样式
     */
    private Set<AgentRunningPattern> agentRunningPatterns;

    /**
     * Agent
     */
    private Set<Agent> agents;
}
