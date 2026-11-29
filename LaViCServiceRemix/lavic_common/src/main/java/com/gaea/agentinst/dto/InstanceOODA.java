package com.gaea.agentinst.dto;

import com.gaea.agent.dto.SmdToOODA;
import lombok.Data;

import java.util.List;

/**
 * The type Instance ooda.
 */
@Data
public class InstanceOODA {
    /**
     * 实例1名称
     */
    private String instance1Name;

    /**
     * 实例1唯一id
     */
    private String instance1Id;

    /**
     * agentKey 1
     */
    private String agentKey1;

    /**
     * agentName
     */
    private String Inst1AgentName;

    /**
     * 实例2名称
     */
    private String instance2Name;


    /**
     * 实例2唯一id
     */
    private String instance2Id;


    /**
     * agentKey2
     */
    private String agentKey2;

    /**
     * agentName
     */
    private String Inst2AgentName;


    /**
     * 实例1对应实例2的感知与信息和ooda值
     */
    private List<SmdToOODA> inst1ToInst2;


    /**
     * 实例2对应实例1的感知与信息和ooda值
     */
    private List<SmdToOODA> inst2ToInst1;
}
