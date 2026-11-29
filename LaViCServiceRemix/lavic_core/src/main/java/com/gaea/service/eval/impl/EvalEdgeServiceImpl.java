package com.gaea.service.eval.impl;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.EvalSystemPlan;
import com.gaea.eval.pojo.EvaluateEdge;
import com.gaea.service.eval.EvalEdgeService;
import com.gaea.service.eval.EvalSysService;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.List;

/**
 * EvalEdgeServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/3/25
 */
@Service
public class EvalEdgeServiceImpl implements EvalEdgeService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private EvalSysService evalSysService;


    @Override
    public EvaluateEdge saveEdge(EvaluateEdge evaluateEdge) {
        evaluateEdge = mongoTemplate.save(evaluateEdge);
        String parentEvalSysSig = evaluateEdge.getParentEvalSysSig();

        EvalSystemPlan evalSystem = evalSysService.getEvalSysById(parentEvalSysSig);

        List<String> evaluateEdgeSigs = evalSystem.getEvaluateEdgeSigs();

        if (evaluateEdgeSigs == null) {
            evaluateEdgeSigs = new ArrayList<>();
        }

        //添加新的叶子节点信息到评估体系中
        evaluateEdgeSigs.add(evaluateEdge.getEdgeSig());
        evalSystem.setEvaluateEdgeSigs(evaluateEdgeSigs);
        evalSysService.updateEvalSys(evalSystem);

        return evaluateEdge;
    }


    /**
     * 删除边
     * @param edgeSig
     * @return
     */
    @Override
    public boolean deleteEdge(String edgeSig) {
        Query query = new Query(Criteria.where("_id").is(edgeSig));
        DeleteResult remove = mongoTemplate.remove(query, EvaluateEdge.class);
        return remove.getDeletedCount()>0;

    }
}
