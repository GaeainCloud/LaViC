package com.gaea.service.agent;



import com.gaea.agent.pojo.AgentRelation;

import java.util.List;

/**
 * The interface Agent relation service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:14
 */
public interface AgentRelationService {
    AgentRelation saveRelation(AgentRelation relation);

    AgentRelation getRelation(String asmkey);

    Boolean deleteRelation(String relationId);

    List<AgentRelation> getAllRelation();
}
