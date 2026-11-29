package com.gaea.service.rlconfig.impl;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.RlConfigUtil;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.rlconfig.pojo.*;
import com.gaea.service.rlconfig.RlConfigService;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.user.pojo.LoginUser;
import com.google.gson.JsonParser;
import com.mongodb.BasicDBObject;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.domain.Sort;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.aggregation.Aggregation;
import org.springframework.data.mongodb.core.aggregation.AggregationResults;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;

/**
 * RlConfigServiceImpl
 * <p>
 *
 * @author LRR
 * @since 2026/1/20
 */
@Service
public class RlConfigServiceImpl implements RlConfigService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private RlConfigUtil rlConfigUtil;

    @Value("${rl.url}")
    private String rlUrl;

    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }


    /**
     * 获取所有的强化学习配置
     *
     * @param configName
     * @param order
     * @param status
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public ResponseResult getAllRlConfig(String userId, String configName, String order, String modelUrl, Integer status, String pageNum, String pageSize) {
        Criteria criteria = new Criteria();

        if(userId!=null && !userId.equals("")){
            criteria.and("audit.createdById").is(userId);
        }

        if (configName != null && !configName.equals("")) {
            criteria.and("rlConfigName").in(configName);
        }

        if (status != null && !status.equals("")) {
            criteria.and("status").is(status);
        }

        if(modelUrl != null && !modelUrl.equals("")){
            criteria.and("modelUrl").ne(null).ne("");
        }

        Query query = new Query(criteria);
        long total = mongoTemplate.count(query, RlConfig.class);


        /* 3. 只有参数非空才追加对应排序 */
        if(order==null || "".equals(order)){
            order= "auidt.createdOn";
        }
        query.with(Sort.by(order));


        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<RlConfig> configs = mongoTemplate.find(query, RlConfig.class);

        PageImpl<RlConfig> protoFields = new PageImpl<>(configs, pageable, total);

        return ResponseResult.success(protoFields);

    }

    /**
     * 分类获取不同状态下强化学习配置的数量
     *
     * @return
     */
    @Override
    public ResponseResult getRlConfigCount(String userId) {
        Criteria criteria = new Criteria();

        if(userId!=null && !userId.equals("")){
            criteria.and("audit.createdById").is(userId);
        }

        // 1. 分组统计 + 总计的聚合
        Aggregation agg = Aggregation.newAggregation(
                Aggregation.match(criteria),

                // 1.1 先分组统计各状态
                Aggregation.group("status")
                        .count().as("count"),

                // 1.2 将分组结果收集到数组，并计算总计
                Aggregation.group()
                        .push(new BasicDBObject("status", "$_id")
                                .append("count", "$count")
                        ).as("items")
                        .sum("count").as("totalCount"),

                // 1.3 展开数组并添加总计字段到每条记录
                Aggregation.unwind("items"),
                Aggregation.project()
                        .and("items.status").as("status")
                        .and("items.count").as("count")
                        .and("totalCount").as("totalCount")
        );

        // 2. 执行聚合
        AggregationResults<Map> results = mongoTemplate.aggregate(agg, "RlConfig", Map.class);

        return ResponseResult.success(results.getMappedResults());
    }

    /**
     * 根据Id查询强化学习配置
     *
     * @param configSig
     * @return
     */
    @Override
    public ResponseResult getRlConfigById(String configSig) {
        RlConfig config = mongoTemplate.findById(configSig, RlConfig.class);
        return ResponseResult.success(config);
    }

    /**
     * 添加强化学习配置
     *
     * @param rlConfig
     * @return
     */
    @Override
    public ResponseResult saveRlConfig(RlConfig rlConfig, String userId) {
        ResponseResult validationResult = validateRlConfig(rlConfig);
        if (validationResult != null) {
            return validationResult;
        }
        //根据想定Id查询实例Id
        Simulation simulation = mongoTemplate.findById(rlConfig.getSimulationSig(), Simulation.class);
        Set<String> instanceSigs = new HashSet<>();
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        for (RunningPattern runningPattern : runningPatterns) {
            List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                String patternAgentInstId = patternAgentUpdate.getPatternAgentInstId();
                instanceSigs.add(patternAgentInstId);
            }
        }

        //获取内置的观测空间参数
        Query query = new Query(Criteria.where("isBuiltIn").is(true));
        List<ProtoField> fields = mongoTemplate.find(query, ProtoField.class);

        List<RlProtoVar> vars = new ArrayList<>();
        for (ProtoField field : fields) {
            RlProtoVar var = new RlProtoVar();
            var.setVarName(field.getField());
            var.setVarType(field.getFieldType());
            var.setVatDesc(field.getDesc());
            vars.add(var);
        }

        RlProtobuf rlProtobuf = new RlProtobuf();
        rlProtobuf.setProtoName("AgentPositionInfo.proto");
        rlProtobuf.setVars(vars);

        List<RlObservationSpace> spaces = new ArrayList<>();
        for (String instanceSig : instanceSigs) {
            RlObservationSpace space = new RlObservationSpace();
            space.setAgentId(instanceSig);
            space.setProto(rlProtobuf);
            spaces.add(space);
        }

        rlConfig.setObservationSpace(spaces);

        //查询内置观测空间参数
        LoginUser loginUser = getCurrentUser(userId);
        Audit audit = new Audit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        rlConfig.setAudit(audit);
        rlConfig.setRlConfigName(simulation.getSimulationName() + "_rl配置");
        rlConfig.setRlConfigDesc(simulation.getSimulationName() + "的强化学习配置");
        rlConfig = mongoTemplate.save(rlConfig);
        return ResponseResult.success(rlConfig);
    }


    /**
     * 修改强化学习配置
     *
     * @param rlConfig
     * @param userId
     * @return
     */
    @Override
    public ResponseResult updateRlConfig(RlConfig rlConfig, String userId) {
        ResponseResult validationResult = validateRlConfig(rlConfig);
        if (validationResult != null) {
            return validationResult;
        }
        LoginUser loginUser = getCurrentUser(userId);
        Audit audit = rlConfig.getAudit();
        audit = AuditUtil.setUpdateAudit(loginUser, audit);
        rlConfig.setAudit(audit);
        rlConfig = mongoTemplate.save(rlConfig);
        return ResponseResult.success(rlConfig);
    }

    private ResponseResult validateRlConfig(RlConfig rlConfig) {
        if (rlConfig == null) {
            return ResponseResult.warn("强化学习配置不能为空");
        }
        if (rlConfig.getEpoch() < 0) {
            return ResponseResult.warn("周期不能为负数");
        }
        if (rlConfig.getEpisode() < 0) {
            return ResponseResult.warn("局数不能为负数");
        }
        if (rlConfig.getLearningRate() <= 0) {
            return ResponseResult.warn("学习率必须为大于0的小数");
        }
        if (rlConfig.getTimeStep() <= 0) {
            return ResponseResult.warn("时间步必须为大于0的小数");
        }
        if (rlConfig.getMaxStep() <= 0) {
            return ResponseResult.warn("最大时间步必须为正整数");
        }
        RlTerminationCondition terminationCondition = rlConfig.getTerminationCondition();
        if (terminationCondition != null) {
            Long timeout = terminationCondition.getTimeout();
            if (timeout != null && timeout <= 0) {
                return ResponseResult.warn("终止条件中的超时时间必须为正整数");
            }
            Long totalMaxStep = terminationCondition.getTotalMaxStep();
            if (totalMaxStep != null && totalMaxStep <= 0) {
                return ResponseResult.warn("终止条件中的最大步数必须为正整数");
            }
        }
        return null;
    }

    /**
     * 删除强化学习配置
     *
     * @param configSig
     * @return
     */
    @Override
    public ResponseResult deleteRlConfig(String configSig) {
        RlConfig config = mongoTemplate.findById(configSig, RlConfig.class);
        DeleteResult remove = mongoTemplate.remove(config);
        if (remove.getDeletedCount() > 0) {
            return ResponseResult.success("删除成功！");
        } else {
            return ResponseResult.error("删除失败！");
        }
    }

    /**
     * 执行训练
     *
     * @param configSig
     * @return
     */
    @Override
    public ResponseResult runRlConfig(String token, String configSig) {
        try {
            RlConfig config = mongoTemplate.findById(configSig, RlConfig.class);
            Audit audit = config.getAudit();
            audit.setToken(token);
            String result = rlConfigUtil.startTrain(config, rlUrl);

            String code = JsonParser.parseString(result).getAsJsonObject().get("code").getAsString();
            if ("200".equals(code)) {
                audit.setStartTime(TimeUtil.getCurrentTime());
                config.setStatus(1);
                mongoTemplate.save(config);
                return ResponseResult.success("启动成功！");
            } else {
                return ResponseResult.fail("启动失败！");
            }
        } catch (Exception e) {
            e.printStackTrace();
            return ResponseResult.fail("启动失败！");
        }
    }


    /**
     * 停止训练
     *
     * @param configSig
     * @return
     */
    @Override
    public ResponseResult stopRlConfig(String configSig) {
        RlConfig config = mongoTemplate.findById(configSig, RlConfig.class);
        try {
            //获取当前训练状态
            String statusResult = rlConfigUtil.getStatus(configSig, rlUrl);
            String statusCode = JsonParser.parseString(statusResult).getAsJsonObject().get("status").getAsString();
            if ("1".equals(statusCode)) {
                String result = rlConfigUtil.stopTrain(configSig, rlUrl);
                String code = JsonParser.parseString(result).getAsJsonObject().get("code").getAsString();
                String modelUrl = JsonParser.parseString(result).getAsJsonObject().get("model_url").getAsString();
                if ("200".equals(code)) {
                    config.setStatus(2);
                    config.setModelUrl(modelUrl);
                    mongoTemplate.save(config);
                    return ResponseResult.success("关闭成功！");
                } else {
                    return ResponseResult.fail("关闭失败！");
                }
            } else {
                config.setStatus(2);
                mongoTemplate.save(config);
                return ResponseResult.success("训练未启动或已从服务端关闭！");
            }
        } catch (Exception e) {
            config.setStatus(2);
            mongoTemplate.save(config);
            return ResponseResult.fail("强化学习服务已关闭！");
        }
    }

}
