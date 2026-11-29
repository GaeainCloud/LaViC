package com.gaea.service.doe;


import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.doe.neo4j.CombatMetric;
import com.gaea.doe.neo4j.OODATriangle;

import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * The interface Ooda service.
 */
public interface OODAService {
    /**
     * Save batch.
     *
     * @param oodaRing the ooda ring
     */
    void saveBatch(Set<OODATriangle> oodaRing);

    /**
     * Update batch.
     *
     * @param oodaRing the ooda ring
     */
    void updateBatch(Set<OODATriangle> oodaRing);

    /**
     * Gets ooda by do e and copy.
     *
     * @param recordSig the doe sig
     * @return the ooda by do e and copy
     */
    List<OODATriangle> getOODAByDoEAndCopy(String recordSig);

    /**
     * Gets sim time by do e and copy.
     *
     * @param oodaSig the ooda sig
     * @return the sim time by do e and copy
     */
    Set<String> getSimTimeByDoEAndCopy(String recordSig,String oodaSig);

    /**
     * Gets ooda by sim time.
     *
     * @param recordSig  the copy no
     * @param oodaSig the ooda sig
     * @param simTime the sim time
     * @return the ooda by sim time
     */
    String getOODABySimTime(String recordSig, String oodaSig, Double simTime);

    /**
     * Gets combat.
     *
     * @param ooda     the ooda
     * @param iffcode  the iffcode
     * @param isLeader the is leader
     * @return the combat
     */
    CombatMetric getCombat(List<OODATriangle> ooda, String iffcode, Boolean isLeader);

    /**
     * Gets agent instance.
     *
     * @param ooda     the ooda
     * @param iffcode  the iffcode
     * @param isLeader the is leader
     * @return the agent instance
     */
    List<AgentInstanceDto> getAgentInstance(List<OODATriangle> ooda, String iffcode, Boolean isLeader);

    /**
     * Gets kill radio.
     *
     * @param recordSig     the copy no
     * @return the kill radio
     */
    Map<String, Integer> getKillRadio(String recordSig);
}
