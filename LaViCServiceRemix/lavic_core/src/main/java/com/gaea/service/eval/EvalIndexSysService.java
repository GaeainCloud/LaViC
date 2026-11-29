package com.gaea.service.eval;

import com.gaea.eval.dto.EvalIndexSystemDto;
import com.gaea.eval.pojo.EvalIndexNode;
import com.gaea.eval.vo.EvalIndexSystemVo;

import java.util.Collection;

/**
 * The interface Eval index sys service.
 */
public interface EvalIndexSysService {
    /**
     * Save eval index sys eval index system.
     *
     * @param evalIndexNode the eval isys dto
     * @return the eval index system
     */
    EvalIndexNode saveEvalIndexSys(EvalIndexNode evalIndexNode, String userId);

    /**
     * Gets eval index sys by id.
     *
     * @param evalIndexSysSig the eval index sys sig
     * @return the eval index sys by id
     */
    EvalIndexNode getEvalIndexSysById(String evalIndexSysSig);

    /**
     * Update eval index sys eval index system.
     *
     * @param evalIndexSystem the eval index system
     * @return the eval index system
     */
    EvalIndexNode updateEvalIndexSys(EvalIndexNode evalIndexSystem);

    /**
     * Delete eval index sys long.
     *
     * @param evalIndexSysSig the eval index sys sig
     * @return the long
     */
    Long deleteEvalIndexSys(String evalIndexSysSig);

}
