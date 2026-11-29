package com.gaea.service.eval.impl;

import cn.hutool.core.bean.BeanUtil;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.doe.gaeactor.ConsensusParamDto;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.eval.dto.EvalSystemPlanDto;
import com.gaea.eval.pojo.EvalResult;
import com.gaea.service.eval.EvalResultService;
import com.gaea.service.eval.EvalSysService;
import com.gaea.simulation.pojo.Simulation;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * EvalResultServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2025/3/18
 */
@Service
public class EvalResultServiceImpl implements EvalResultService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private GaeactorUtil gaeactorUtil;
    @Autowired
    private EvalSysService evalSysService;


    /**
     * 根据想定名称模糊查询评估结果
     *
     * @param simulationName
     * @return
     */
    @Override
    public List<EvalResult> getAllEvalResult(String simulationName) {
        Query query = new Query();
        if (simulationName != null) {
            query.addCriteria(Criteria.where("simulationName").regex(".*" + simulationName + ".*"));
        }
        return mongoTemplate.find(query, EvalResult.class);
    }

    /**
     * 保存仿真运行的评估结果
     *
     * @param connect
     */
    @Override
    public EvalResult saveEvalResult(DoeInstanceConnect connect, String simulationSig) {
        //获取想定绑定的评估体系
        Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);
        List<String> evalSysPlanSigs = simulation.getEvalSysPlanSigs();
        if (evalSysPlanSigs == null || evalSysPlanSigs.isEmpty()) {
            return null;
        }
        EvalSystemPlanDto evalSys = evalSysService.getGaeactorEvalSys(evalSysPlanSigs.get(0));


        //获取gaeactor连接路径
        String gaeactorConnectPath = connect.getPorts().stream()
                .filter(port -> "gaeactor_process_monitor_http_port".equals(port.getName()))
                .findFirst()
                .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                .orElse(null);
        gaeactorUtil.systemEvaluatePlan(evalSys, gaeactorConnectPath);

        try {
            Thread.sleep(5000);
        } catch (InterruptedException e) {
            throw new RuntimeException(e);
        }

        //获取结果并保存
        ConsensusParamDto consensusParamDto = gaeactorUtil.getSystemEvaluateResult(gaeactorConnectPath);
        EvalResult evalResult = new EvalResult();

        BeanUtil.copyProperties(connect, evalResult);
        BeanUtil.copyProperties(consensusParamDto, evalResult);

        evalResult.setSimStartTime(simulation.getAudit().getStartTime());
        return mongoTemplate.save(evalResult);

    }


    /**
     * 根据Id查询想定评估结果
     *
     * @param evalSig
     * @return
     */
    @Override
    public EvalResult getEvalResultById(String evalSig) {
        return mongoTemplate.findById(evalSig, EvalResult.class);
    }
}
