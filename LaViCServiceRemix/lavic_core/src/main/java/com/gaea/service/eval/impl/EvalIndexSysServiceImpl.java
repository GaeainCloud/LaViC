package com.gaea.service.eval.impl;


import com.gaea.eval.dto.EvalIndexSystemDto;
import com.gaea.eval.pojo.EvalIndexNode;
import com.gaea.eval.pojo.EvalSystemPlan;
import com.gaea.eval.vo.EvalIndexSystemVo;
import com.gaea.service.eval.EvalIndexSysService;
import com.gaea.service.eval.EvalSysService;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;
import java.util.stream.Collectors;

/**
 * The type Eval index sys service.
 */
@Service
public class EvalIndexSysServiceImpl implements EvalIndexSysService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private EvalSysService evalSysService;


    /**
     * 添加评估指标
     *
     * @param evalIndexNode
     * @return
     */
    @Override
    public EvalIndexNode saveEvalIndexSys(EvalIndexNode evalIndexNode, String userId) {

        String parentEvalSysSig = evalIndexNode.getParentEvalSysSig();

        EvalIndexNode eval = mongoTemplate.save(evalIndexNode);

        EvalSystemPlan evalSystem = evalSysService.getEvalSysById(parentEvalSysSig);

        List<String> evalSysIndices = evalSystem.getEvaluateNodeSigs();

        if (evalSysIndices == null) {
            evalSysIndices = new ArrayList<>();
        }

        //添加新的叶子节点信息到评估体系中
        evalSysIndices.add(eval.getEvalIdxSysSig());
        evalSystem.setEvaluateNodeSigs(evalSysIndices);
        evalSysService.updateEvalSys(evalSystem);

        return eval;
    }


    /**
     * 根据Id查询评估指标
     *
     * @param evalIndexSysSig
     * @return
     */
    @Override
    public EvalIndexNode getEvalIndexSysById(String evalIndexSysSig) {
        return mongoTemplate.findById(evalIndexSysSig, EvalIndexNode.class);
    }


    /**
     * 修改评估指标
     *
     * @param evalIndexSystem
     * @return
     */
    @Override
    public EvalIndexNode updateEvalIndexSys(EvalIndexNode evalIndexSystem) {
        return mongoTemplate.save(evalIndexSystem);
    }


    /**
     * 删除评估指标
     *
     * @param evalIndexSysSig
     * @return
     */
    @Override
    public Long deleteEvalIndexSys(String evalIndexSysSig) {
        // 创建查询对象
        EvalIndexNode evalIndexNode = mongoTemplate.findById(evalIndexSysSig,EvalIndexNode.class);
        String evalSig = evalIndexNode.getEvalIdxSysSig();
        String parentEvalSysSig = evalIndexNode.getParentEvalSysSig();

        EvalSystemPlan evalSystem = evalSysService.getEvalSysById(parentEvalSysSig);

        List<String> evalSysIndices = evalSystem.getEvaluateNodeSigs();
        evalSysIndices.remove(evalSig);
        evalSystem.setEvaluateNodeSigs(evalSysIndices);
        evalSysService.updateEvalSys(evalSystem);

        // 执行查询
        DeleteResult remove = mongoTemplate.remove(evalIndexNode);

        return remove.getDeletedCount();
    }


    private void addChildNode(EvalIndexSystemVo parentNode, EvalIndexSystemVo childNode) {
        if (parentNode.getChildEvalIdxSys() == null) {
            parentNode.setChildEvalIdxSys(new ArrayList<>());
        }
        parentNode.getChildEvalIdxSys().add(childNode);
    }


    private EvalIndexSystemVo createNode(EvalIndexNode system) {
        EvalIndexSystemVo node = new EvalIndexSystemVo();
        BeanUtils.copyProperties(system, node);
        return node;
    }

}
