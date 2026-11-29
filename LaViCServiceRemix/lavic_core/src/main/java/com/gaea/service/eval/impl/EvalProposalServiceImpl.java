package com.gaea.service.eval.impl;

import com.fasterxml.jackson.databind.ObjectMapper;

import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.common.EvalResultConfig;
import com.gaea.common.ExportConfig;
import com.gaea.eval.dto.EvalResultDto;
import com.gaea.eval.pojo.*;
import com.gaea.service.eval.EvalProposalService;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.CreateWrapper;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.model.MinioCommon;
import com.google.gson.Gson;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;
import org.taskflow.core.DagEngine;
import org.taskflow.core.operator.IOperator;
import org.taskflow.core.thread.pool.CustomThreadPool;
import org.taskflow.core.wrapper.OperatorWrapper;
import org.springframework.beans.BeanUtils;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ExecutorService;

@Service
public class EvalProposalServiceImpl implements EvalProposalService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Autowired
    private CreateWrapper createWrapper;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private MinioCommon minioCommon;
    @Autowired
    private DirectoryUtil directoryUtil;

    private ObjectMapper mapper = new ObjectMapper();


    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }

    @Override
    public Page<EvalProposal> getAllEvalProposal(String evalSchemaName, String pageNum, String pageSize) {
        Criteria criteria = new Criteria();

        if (evalSchemaName != null && !evalSchemaName.equals("")) {
            criteria.and("evalSchemaName").regex(".*" + evalSchemaName + ".*");
        }

        Query query = new Query(criteria);

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<EvalProposal> evalProposalList = mongoTemplate.find(query, EvalProposal.class);

        List<EvalProposal> all = mongoTemplate.findAll(EvalProposal.class);

        return new PageImpl<>(evalProposalList, pageable, all.size());
    }


    @Override
    public EvalProposal saveEvalProposal(EvalProposal evalProposal, String userId) {
        LoginUser loginUser = getCurrentUser(userId);

        Audit audit = evalProposal.getAudit();
        if (audit == null) {
            audit = new Audit();
        }

        audit.setCreatedBy(loginUser.getUsername());
        audit.setCreatedOn(TimeUtil.getCurrentTime());

        evalProposal.setAudit(audit);

        return mongoTemplate.save(evalProposal);
    }

    @Override
    public EvalProposal updateEvalProposal(EvalProposal evalProposal, String userId) {
        LoginUser loginUser = getCurrentUser(userId);

        Audit audit = evalProposal.getAudit();
        if (audit == null) {
            audit = new Audit();
        }

        audit.setUpdatedBy(loginUser.getUsername());
        audit.setUpdatedOn(TimeUtil.getCurrentTime());

        evalProposal.setAudit(audit);

        return mongoTemplate.save(evalProposal);
    }

    @Override
    public EvalProposal getEvalProposalById(String id) {
        return mongoTemplate.findById(id, EvalProposal.class);
    }

    @Override
    public boolean removeEvalProposal(String id) {
        EvalProposal evalProposal = mongoTemplate.findById(id, EvalProposal.class);
        DeleteResult remove = mongoTemplate.remove(evalProposal);
        return remove.getDeletedCount() > 0;
    }


    /**
     * 运行工作流
     *
     * @param evalSchemaSig
     */
    @Override
    public EvalProposal runEvalProposal(String evalSchemaSig) {
        System.out.println(evalSchemaSig);
        //根据Id查询评估方案
        EvalProposal evalProposal = mongoTemplate.findById(evalSchemaSig, EvalProposal.class);

        if (evalProposal == null) {
            System.out.println("评估方案不存在");
            return null;
        }

        //获取数据源节点
        List<EvalSchemaDataSource> evalSchemaDataSources = evalProposal.getEvalSchemaDataSources();

        //获取数据节点
        List<EvalSchemaNode> evalSchemaNodes = evalProposal.getEvalSchemaNodes();

        //获取结果节点
        List<EvalSchemaDataSink> evalSchemaDataSinks = evalProposal.getEvalSchemaDataSinks();

        ExecutorService executor = CustomThreadPool.newFixedThreadPoolWrapper(10);
        DagEngine engine = new DagEngine(executor);
        Map<String, IOperator> operators = createWrapper.createOperator();
        Map<String, OperatorWrapper<Object, Object>> sourceWrappers = new HashMap<String, OperatorWrapper<Object, Object>>();
        Map<String, OperatorWrapper<Object, Object>> nodeWrappers = new HashMap<String, OperatorWrapper<Object, Object>>();
        Map<String, OperatorWrapper<Object, Object>> resultWrappers = new HashMap<String, OperatorWrapper<Object, Object>>();

        // 指定文件路径
        //获取评估方案名称和id
        String evalSchemaName = evalProposal.getEvalSchemaName();

        String agentLocalRepo = directoryUtil.agentDir;
        String filePath = agentLocalRepo + "evaLog" + File.separator + evalSchemaName + UUID.randomUUID() + ".log";

        //创建输出节点参数
        String endpoint = minioCommon.endpoint;
        Integer port = minioCommon.port;
        String accessKey = minioCommon.accessKey;
        String secretKey = minioCommon.secretKey;
        String bucketName = minioCommon.bucketName;


        Path path = Paths.get(filePath);

        // 检查父目录是否存在，如果不存在则创建
        try {
            Files.createDirectories(path.getParent());
        } catch (IOException e) {
            e.printStackTrace();
        }


        // 使用try-with-resources语句来确保资源被正确关闭
        try (FileOutputStream fos = new FileOutputStream(filePath);
             PrintStream ps = new PrintStream(fos)) {

            // 将System.out重定向到文件
            System.setOut(ps);

            // 现在，所有System.out.println的输出都会写入到文件中
            System.out.println("开始执行评估方案");


            //创建数据源节点执行器

            for (EvalSchemaDataSource source : evalSchemaDataSources) {
                //获取节点名称
                String esdsrcNodeName = source.getEsdsrcNodeNameI18n();
                System.out.println("节点名称：" + esdsrcNodeName);
                IOperator operator = operators.get(esdsrcNodeName);
                //配置数据源参数
                if (esdsrcNodeName.equals("SqliteData")) {
                    operator = createWrapper.createSqlite(source.getEsdsrcNodeParams());
                }

                if (esdsrcNodeName.equals("JsonData")) {
                    operator = createWrapper.createJsonData(source.getEsdsrcInputData());
                }

                if (operator == null) {
                    System.out.println("操作器为空");
                    continue;
                }

                //获取下游节点列表
                List<String> esdsrcDownNodeIds = source.getEsdsrcDownNodeIds();
                // 使用流将List转换为数组
                String[] esdsrcDownNodeIdArray = esdsrcDownNodeIds.stream().toArray(String[]::new);

                OperatorWrapper<Object, Object> wrapper = new OperatorWrapper<Object, Object>()
                        .id(source.getEsdsrcSig())
                        .engine(engine)
                        .operator(operator)
                        .next(esdsrcDownNodeIdArray)
                        .context(source.getEsdsrcLocalDir());

                sourceWrappers.put(source.getEsdsrcSig(), wrapper);
            }


            //创建数据处理节点执行器
            for (EvalSchemaNode node : evalSchemaNodes) {
                String esNodePluginName = node.getEsNodePluginNameI18n();
                System.out.println("节点名称：" + esNodePluginName);
                IOperator operator = operators.get(esNodePluginName);
                if (esNodePluginName.equals("TxtExtra")) {
                    operator = createWrapper.createTxtExtra(node.getEsNodePluginParams());
                }
                if (operator == null) {
                    System.out.println("操作器为空");
                    continue;
                }

                //获取上游节点列表
                List<String> esNodeUpstream = node.getEsNodeUpstream();
                // 使用流将List转换为数组
                String[] esNodeUpstreamArray = esNodeUpstream.stream().toArray(String[]::new);

                //获取下游节点列表
                List<String> esNodeDownstream = node.getEsNodeDownstream();
                // 使用流将List转换为数组
                String[] esNodeDownstreamArray = esNodeDownstream.stream().toArray(String[]::new);


                OperatorWrapper<Object, Object> wrapper = new OperatorWrapper<Object, Object>()
                        .id(node.getEsNodeSig())
                        .engine(engine)
                        .depend(esNodeUpstreamArray)
                        .addParamFromWrapperId(esNodeUpstreamArray)
                        .next(esNodeDownstreamArray)
                        .operator(operator);
                nodeWrappers.put(node.getEsNodeSig(), wrapper);

            }


            //创建数据导出节点执行器

            for (EvalSchemaDataSink sink : evalSchemaDataSinks) {
                ExportConfig sinkConfig = new ExportConfig(endpoint, port, accessKey, secretKey, bucketName, filePath);
                String esdsnkName = sink.getEsdsnkNameI18n();
                System.out.println("节点名称：" + esdsnkName);
                IOperator operator = operators.get(esdsnkName);
                if (operator == null) {
                    System.out.println("操作器为空");
                    continue;
                }

                //获取上游节点ID
                List<String> esdsnkUpIds = sink.getEsdsnkUpIds();
                // 使用流将List转换为数组
                String[] esdsnkUpIdsArray = esdsnkUpIds.stream().toArray(String[]::new);

                if (esdsnkName.equals("DataFrame")) {
                    //构建执行器
                    OperatorWrapper<Object, Object> wrapper = new OperatorWrapper<Object, Object>()
                            .id(sink.getEsdsnkSig())
                            .engine(engine)
                            .depend(esdsnkUpIdsArray)
                            .addParamFromWrapperId(esdsnkUpIdsArray)
                            .operator(operator);
                    resultWrappers.put(sink.getEsdsnkSig(), wrapper);
                } else {
                    //构建执行器
                    OperatorWrapper<Object, Object> wrapper = new OperatorWrapper<Object, Object>()
                            .id(sink.getEsdsnkSig())
                            .engine(engine)
                            .depend(esdsnkUpIdsArray)
                            .context(sinkConfig)
                            .operator(operator);
                    resultWrappers.put(sink.getEsdsnkSig(), wrapper);
                }

            }

            engine.runAndWait(9000);
            if (engine.getEx() != null) {
                engine.getEx().printStackTrace();
            }

            //获取每个执行起输出结果
            evalProposal = getWrapperOutPut(sourceWrappers, nodeWrappers, resultWrappers, evalProposal);

            ps.close();

            return evalProposal;
        } catch (Exception e) {
            e.printStackTrace();
        }


        return null;

    }

    @Override
    public EvalProposal updateJsonData(EvalResultDto evalResult) {
        // 创建 Gson 实例
        Gson gson = new Gson();
        EvalProposal evalProposal = mongoTemplate.findById(evalResult.getEvalProposalSig(), EvalProposal.class);
        List<EvalSchemaDataSource> evalSchemaDataSources = evalProposal.getEvalSchemaDataSources();
        EvalResultConfig evalRs = new EvalResultConfig();
        BeanUtils.copyProperties(evalResult, evalRs);
        EvalSchemaDataSource evalSDataSource = null;
        for (EvalSchemaDataSource evalSchemaDataSource : evalSchemaDataSources) {
            if (evalResult.getEvalComponentSig().equals(evalSchemaDataSource.getEsdsrcSig())) {
                evalSDataSource = evalSchemaDataSource;
                break;
            }
        }
        evalSchemaDataSources.remove(evalSDataSource);
        evalSDataSource.setEsdsrcInputData(gson.toJson(evalRs));
        evalSDataSource.setEsdsrcNodeParams(evalResult.getEvalRsSig());
        evalSchemaDataSources.add(evalSDataSource);


        evalProposal.setEvalSchemaDataSources(evalSchemaDataSources);


        return mongoTemplate.save(evalProposal);
    }

    /**
     * 处理执行结果
     *
     * @param sourceWrappers
     * @param nodeWrappers
     * @param resultWrappers
     */
    private EvalProposal getWrapperOutPut(Map<String, OperatorWrapper<Object, Object>> sourceWrappers,
                                          Map<String, OperatorWrapper<Object, Object>> nodeWrappers,
                                          Map<String, OperatorWrapper<Object, Object>> resultWrappers, EvalProposal eval) {
        //获取数据源节点
        List<EvalSchemaDataSource> evalSchemaDataSources = eval.getEvalSchemaDataSources();

        for (EvalSchemaDataSource source : evalSchemaDataSources) {
            String esdsrcSig = source.getEsdsrcSig();
            OperatorWrapper<Object, Object> wrapper = sourceWrappers.get(esdsrcSig);
            Object result = wrapper.getOperatorResult().getResult();
            source.setEsdsrcOutputData(result);
        }


        //获取数据节点
        List<EvalSchemaNode> evalSchemaNodes = eval.getEvalSchemaNodes();
        for (EvalSchemaNode node : evalSchemaNodes) {
            String esdsrcSig = node.getEsNodeSig();
            OperatorWrapper<Object, Object> wrapper = nodeWrappers.get(esdsrcSig);
            Object result = wrapper.getOperatorResult().getResult();
            node.setEsNodeOutput(result);
        }


        //获取结果节点
        List<EvalSchemaDataSink> evalSchemaDataSinks = eval.getEvalSchemaDataSinks();
        for (EvalSchemaDataSink sink : evalSchemaDataSinks) {
            String esdsrcSig = sink.getEsdsnkSig();
            OperatorWrapper<Object, Object> wrapper = resultWrappers.get(esdsrcSig);
            Object result = wrapper.getOperatorResult().getResult();
            sink.setEsdsnkOutputData(result);
        }

        eval.setEvalSchemaDataSources(evalSchemaDataSources);
        eval.setEvalSchemaNodes(evalSchemaNodes);
        eval.setEvalSchemaDataSinks(evalSchemaDataSinks);

        eval = mongoTemplate.save(eval);
        return eval;
    }
}
