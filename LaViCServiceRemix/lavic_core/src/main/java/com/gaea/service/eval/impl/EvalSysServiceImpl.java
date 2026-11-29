package com.gaea.service.eval.impl;


import cn.hutool.core.bean.BeanUtil;
import cn.hutool.core.date.DateUtil;
import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.eval.dto.EvalSystemPlanDto;
import com.gaea.eval.pojo.ConsensusParam;
import com.gaea.eval.pojo.EvalIndexNode;
import com.gaea.eval.pojo.EvalSystemPlan;
import com.gaea.eval.pojo.EvaluateEdge;
import com.gaea.service.eval.EvalSysService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;
import org.springframework.web.multipart.MultipartFile;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.stream.Collectors;

/**
 * The type Eval sys service.
 */
@Service
public class EvalSysServiceImpl implements EvalSysService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private DirectoryUtil directoryUtil;

    ObjectMapper mapper = new ObjectMapper();

    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }

    /**
     * 添加评估体系
     *
     * @param evalSystem
     * @return
     */
    @Override
    public EvalSystemPlan saveEvalSys(EvalSystemPlan evalSystem, String userId) {
        //获取用户信息
        LoginUser loginUser = getCurrentUser(userId);
        Audit audit = evalSystem.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit.setCreatedBy(loginUser.getUsername());
        audit.setCreatedOn(TimeUtil.getCurrentTime());
        evalSystem.setAudit(audit);
        return mongoTemplate.save(evalSystem);
    }


    /**
     * 添加评估体系
     *
     * @param evalSystem
     * @return
     */
    @Override
    public EvalSystemPlan updateEvalSys(EvalSystemPlan evalSystem) {
        return mongoTemplate.save(evalSystem);
    }


    /**
     * 查询所有
     *
     * @return
     */
    @Override
    public List<EvalSystemPlan> getAllEvalSys(String pageSize, String pageNum) {
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        Query query = new Query();
        query.with(pageable);
        return mongoTemplate.find(query, EvalSystemPlan.class);
    }

    /**
     * 删除评估体系
     *
     * @param evalSysSig
     * @return
     */
    @Override
    public boolean deleteEvalSys(String evalSysSig) {
        EvaluateEdge evalSys = mongoTemplate.findById(evalSysSig, EvaluateEdge.class);
        if (evalSys != null) {
            DeleteResult result = mongoTemplate.remove(evalSys);
            return result.getDeletedCount() > 0;
        }
        return false;

    }

    @Override
    public EvalSystemPlan getEvalSysById(String evalSysSig) {
        return mongoTemplate.findById(evalSysSig, EvalSystemPlan.class);
    }

    /**
     * 导入指标体系
     *
     * @param file
     * @param userId
     * @return
     */
    @Override
    public List<EvalSystemPlan> inputEvalSys(MultipartFile file, String userId) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return null;
            }

            //获取用户信息
            LoginUser loginUser = getCurrentUser(userId);


            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            List<EvalSystemPlan> evalSys = mapper.readValue(tempFile, new TypeReference<List<EvalSystemPlan>>() {
            });

            for (EvalSystemPlan evalSystem : evalSys) {
                Audit audit = evalSystem.getAudit();
                if (audit == null) {
                    audit = new Audit();
                }
                audit.setCreatedBy(loginUser.getUsername());
                audit.setCreatedOn(TimeUtil.getCurrentTime());
                evalSystem.setAudit(audit);
                mongoTemplate.save(evalSystem);
            }
            return evalSys;

        } catch (IOException e) {
            e.printStackTrace();
        }

        return null;
    }


    /**
     * 判断评估体系是否重复
     *
     * @param file
     * @param userId
     * @return
     */
    @Override
    public ResponseResult isExistEvalSys(MultipartFile file, String userId) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return ResponseResult.error("上传的文件为空");
            }

            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            List<EvalSystemPlan> evalSys = mapper.readValue(tempFile, new TypeReference<List<EvalSystemPlan>>() {
            });

            for (EvalSystemPlan evalSystem : evalSys) {
                evalSystem = mongoTemplate.findById(evalSystem.getEvalSysPlanSig(), EvalSystemPlan.class);
                if (evalSystem != null) {
                    return ResponseResult.success("评估体系" + evalSystem.getEvalSysPlanSig() + "已存在");
                }
            }

            return ResponseResult.success(evalSys);

        } catch (IOException e) {
            e.printStackTrace();
        }

        return ResponseResult.error("导入失败");
    }

    /**
     * 导出评估体系
     *
     * @param evalSysIds
     * @return
     */
    @Override
    public ResponseEntity exportEvalSys(List<String> evalSysIds) {
        List<EvalSystemPlan> evalSysList = new ArrayList<>();
        for (String evalSysId : evalSysIds) {
            EvalSystemPlan evalSys = mongoTemplate.findById(evalSysId, EvalSystemPlan.class);
            if (evalSys != null) {
                evalSysList.add(evalSys);
            }
        }

        String date = DateUtil.format(new Date(), "yyyyMMddHHmmss");
        exportUtil.convertEvalSysListToFile(directoryUtil.agentDir, evalSysList, date);
        try {
            ResponseEntity responseEntity = exportUtil.export(directoryUtil.agentDir, date + "_evalSys.json");
            return responseEntity;
        } catch (Exception e) {
            e.printStackTrace();
        }

        return null;
    }

    /**
     * 获取要发送给gaeactor的想定评估体系
     *
     * @param evalSig
     * @return
     */
    @Override
    public EvalSystemPlanDto getGaeactorEvalSys(String evalSig) {
        EvalSystemPlanDto evalSystemPlanDto = new EvalSystemPlanDto();

        EvalSystemPlan evalSys = mongoTemplate.findById(evalSig, EvalSystemPlan.class);

        BeanUtil.copyProperties(evalSys, evalSystemPlanDto);

        //获取共识参数列表
        List<String> consensusParamSigs = evalSys.getConsensusParamSigs();
        if (consensusParamSigs != null) {
            Query consensusParamQuery = new Query(Criteria.where("_id").in(consensusParamSigs));
            List<ConsensusParam> consensusParams = mongoTemplate.find(consensusParamQuery, ConsensusParam.class);
            evalSystemPlanDto.setConsensusParams(consensusParams);
        }


        //获取节点信息列表
        List<String> evaluateNodeSigs = evalSys.getEvaluateNodeSigs();
        if (evaluateNodeSigs != null) {
            Query evaluateNodeQuery = new Query(Criteria.where("_id").in(evaluateNodeSigs));
            List<EvalIndexNode> evaluateNodes = mongoTemplate.find(evaluateNodeQuery, EvalIndexNode.class);
            evalSystemPlanDto.setEvaluateNodes(evaluateNodes);
        }


        //获取边列表
        List<String> evaluateEdgeSigs = evalSys.getEvaluateEdgeSigs();
        if (evaluateEdgeSigs != null) {
            Query evaluateEdgeQuery = new Query(Criteria.where("_id").in(evaluateEdgeSigs));
            List<EvaluateEdge> evaluateEdges = mongoTemplate.find(evaluateEdgeQuery, EvaluateEdge.class);
            evalSystemPlanDto.setEvaluateEdges(evaluateEdges);
        }

        return evalSystemPlanDto;
    }


}
