package com.gaea.agent.dto;


import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.pojo.NeoRelation;
import lombok.Data;

import java.util.List;

/**
 * The type Neo dto.
 */
@Data
public class NeoDto {

    /**
     * Neo4j节点
     */
    private List<AgentInstanceDto> instances ;

    /**
     * 节点与节点之间的关系
     */
    private List<NeoRelation> relations ;
}
