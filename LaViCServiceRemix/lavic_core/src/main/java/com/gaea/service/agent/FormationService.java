package com.gaea.service.agent;



import com.gaea.agentinst.dto.FormationDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.doe.gaeactor.Formations;
import io.swagger.annotations.ApiParam;
import org.springframework.data.domain.Page;
import org.springframework.web.bind.annotation.RequestParam;

import java.util.List;

/**
 * The interface Formation service.
 */
public interface FormationService {
    /**
     * Save formation formation.
     *
     * @param formation the formation
     * @return the formation
     */
    Formation saveFormation(Formation formation);

    /**
     * Delete formation boolean.
     *
     * @param formationSig the formation sig
     * @return the boolean
     */
    boolean deleteFormation(String formationSig);

    /**
     * Gets all formation.
     *
     * @return the all formation
     */
    Page<Formation> getAllFormation(Integer formationPattern,String formationName, String pageNum, String pageSize);


    /**
     * Gets formation by id.
     *
     * @param formationSig the formation sig
     * @return the formation by id
     */
    Formation getFormationById(String formationSig);

    /**
     * Save member formation.
     *
     * @param member the member
     * @return the formation
     */
    Formation saveMember(FormationMemberDto member);

    /**
     * Delete member formation.
     *
     * @param formationSig the formation sig
     * @param memberId     the member id
     * @return the formation
     */
    Formation deleteMember(String formationSig, String memberId);

    /**
     * Gets formation by agent id.
     *
     * @param agentId       the agent id
     * @param simulationSig the simulation sig
     * @return the formation by agent id
     */
    List<FormationDto> getFormationByAgentId(String agentId, String simulationSig);

    /**
     * Gets repeated agent inst.
     *
     * @param formationSig  the formation sig
     * @param simulationSig the simulation sig
     * @return the repeated agent inst
     */
    List<FormationMember> getRepeatedAgentInst(String formationSig, String simulationSig);

    /**
     * Delete member from all formation.
     *
     * @param agentId the agent id
     */
    void deleteMemberFromAllFormation(String agentId);

}
