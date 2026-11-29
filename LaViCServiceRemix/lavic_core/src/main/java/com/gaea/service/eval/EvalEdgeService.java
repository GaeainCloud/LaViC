package com.gaea.service.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.EvaluateEdge;

/**
 * EvalEdgeService
 * <p>
 *
 * @author LRR
 * @since 2025/3/25
 */
public interface EvalEdgeService {
    EvaluateEdge saveEdge(EvaluateEdge evaluateEdge);

    boolean deleteEdge(String edgeSig);
}
