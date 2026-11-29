package com.gaea.service.eval;

import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.eval.pojo.EvalResult;

import java.util.List;

/**
 * EvalResultService
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
public interface EvalResultService {
    List<EvalResult> getAllEvalResult(String simulationName);

    EvalResult saveEvalResult(DoeInstanceConnect connects,String simulationSig);

    EvalResult getEvalResultById(String evalSig);
}
