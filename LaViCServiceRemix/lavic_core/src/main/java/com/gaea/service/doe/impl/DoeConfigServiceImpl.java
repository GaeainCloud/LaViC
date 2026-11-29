package com.gaea.service.doe.impl;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.Doctrine;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.build.BuildAgent;
import com.gaea.check.pojo.SchemaError;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.pojo.SimulationStatus;
import com.gaea.cmo.util.*;
import com.gaea.debugger.dto.DebugDir;
import com.gaea.doe.dto.*;
import com.gaea.doe.gaeactor.*;
import com.gaea.doe.pojo.*;
import com.gaea.doe.pojo.Experiment;
import com.gaea.eval.pojo.EvalResult;
import com.gaea.log.LogContext;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentRunningPatternService;
import com.gaea.service.agent.AgentService;
import com.gaea.service.agent.SimulationService;
import com.gaea.service.doe.*;
import com.gaea.service.eval.EvalResultService;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.simulation.pojo.WeatherModel;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.TenantSimulation;
import com.gaea.util.CommonUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.GlobalVariableManager;
import com.gaea.util.doe.ExperimentDesignUtil;
import com.gaea.util.doe.GaeactorCommand;
import com.gaea.util.schema.SchemaUtil;
import com.gaea.util.schema.DoeSchemaUtil;
import com.gaea.util.redis.RedisData;
import com.gaea.util.redis.RedisThread;
import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import com.mongodb.client.result.DeleteResult;
import com.networknt.schema.ValidationMessage;
import org.jetbrains.annotations.Nullable;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Lazy;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.HttpHeaders;
import org.springframework.http.HttpStatus;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;
import org.springframework.web.multipart.MultipartFile;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.*;
import java.util.concurrent.*;
import java.util.stream.Collectors;

/**
 * Doe接口实现类
 *
 * @author lrr
 * @since 2023 /8/16 10:10
 */
@Service
public class DoeConfigServiceImpl implements DoeConfigService {
    private static final Logger LOGGER = LoggerFactory.getLogger(DoeConfigServiceImpl.class);

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private DoeResultService doeInstanceService;
    @Autowired
    private PortService portService;
    @Autowired
    private CommonUtil commonUtil;
    @Autowired
    private SimulationRecordService simulationRecordService;
    @Autowired
    private ExperimentDesignUtil experimentDesignUtil;
    @Autowired
    private OODAService oodaService;
    @Autowired
    private DoeSchemaUtil schemaUtil;
    @Autowired
    private GaeactorUtil gaeactorUtil;
    @Autowired
    private DoeInstanceConnectService doeInstanceConnectService;
    @Autowired
    private EvalResultService evalResultService;

    @Autowired
    private UserRecordService userRecordService;
    private final SimulationService simulationService;
    private final AgentRunningPatternService agentRunningPatternService;
    @Autowired
    private DirectoryUtil directoryUtil;

    @Autowired
    private SchemaUtil agentSchemaUtil;

    Map<String, LinkedList<DoeProgress>> progressMap = new HashMap<>();


    /**
     * 懒加载
     *
     * @param simulationService          想定服务实现类
     * @param agentRunningPatternService 运行样式服务实现类
     */
    @Autowired
    public DoeConfigServiceImpl(@Lazy SimulationService simulationService, @Lazy AgentRunningPatternService agentRunningPatternService) {
        this.simulationService = simulationService;
        this.agentRunningPatternService = agentRunningPatternService;
    }

    @Autowired
    private AgentService agentService;

    @Autowired
    private AgentInstanceService agentInstanceService;

    Gson gson = new GsonBuilder().disableHtmlEscaping().create();

    GaeactorCommand command = new GaeactorCommand();


    /**
     * The Mapper.
     */
    ObjectMapper mapper = new ObjectMapper();

    private static ExecutorService executorService = Executors.newFixedThreadPool(100);

    /**
     * 获取或创建线程池
     */
    private ExecutorService getExecutorService() {
        if (executorService.isTerminated() || executorService.isShutdown()) {
            return Executors.newFixedThreadPool(100);
        }
        return executorService;
    }


    /**
     * 根据用户ID查询用户信息
     *
     * @param userId 用户Id
     * @return 当前登录的用户
     */
    private LoginUser getLoginUser(String userId) {
        return mongoTemplate.findById(userId, LoginUser.class);
    }


    /**
     * 添加实验设计配置
     * 新增的DOE以及运行会有一个默认的参数 --- 任务路径，其余参数需要修改DoE时候重新设置运行
     * 三种算法分析：
     * 1、均匀设计（所有算法生成的运行数量要与最大样本量做比较，超出最大样本量按照最大样本量取值）
     * 1.1 田口算法：利用正交表进行实验设计
     * 1.2 二水平K因子：每个因子有两个水平（水平在最大值和最小值中随机取值）
     * 1.3 网格全因子：所有可能的因素水平
     * 2、相对设计
     * 一个因子相对于另外一个因子的倍数。 Y因子是X因子的几倍。超出取值范围后选择最大值。
     * 3、自由设计
     * 选因子，选择该因子的水平，选因子并为该因子赋值。
     * <p>
     * 排优
     * 计算公式：比率=(数值−范围下限/范围上限−范围下限)×100%
     * 当数值等于范围下限时，比率为0%
     * 当数值等于范围上限时，比率为100%
     * 计算运行中每一个值相对于DoE中每一个参数的范围的比率。
     * 比率之和/参数的的总数 即为排优的参照数值。
     *
     * @param doeConfig Doe配置的Id
     * @return 添加Doe成功与否的提示信息
     */
    @Override
    public DoEConfig update(DoEConfig doeConfig) {
        return mongoTemplate.save(doeConfig);
    }

    /**
     * 添加实验设计配置
     * 新增的DOE以及运行会有一个默认的参数 --- 任务路径，其余参数需要修改DoE时候重新设置运行
     * 三种算法分析：
     * 1、均匀设计（所有算法生成的运行数量要与最大样本量做比较，超出最大样本量按照最大样本量取值）
     * 1.1 田口算法：利用正交表进行实验设计
     * 1.2 二水平K因子：每个因子有两个水平（水平在最大值和最小值中随机取值）
     * 1.3 网格全因子：所有可能的因素水平
     * 2、相对设计
     * 一个因子相对于另外一个因子的倍数。 Y因子是X因子的几倍。超出取值范围后选择最大值。
     * 3、自由设计
     * 选因子，选择该因子的水平，选因子并为该因子赋值。
     * <p>
     * 排优
     * 计算公式：比率=(数值−范围下限/范围上限−范围下限)×100%
     * 当数值等于范围下限时，比率为0%
     * 当数值等于范围上限时，比率为100%
     * 计算运行中每一个值相对于DoE中每一个参数的范围的比率。
     * 比率之和/参数的的总数 即为排优的参照数值。
     *
     * @param doeConfig Doe配置的Id
     * @return 添加Doe成功与否的提示信息
     */
    @Override
    public ResponseResult saveDoe(DoEConfig doeConfig, String userId) {
        //1、获取当前登录的用户信息
        LoginUser loginUser = getLoginUser(userId);

        //2、获取DOE的采样方法
        String samplingMethod = doeConfig.getSamplingMethod();
        //3、获取DOE分析因子
        String factorDesign = doeConfig.getFactorDesign();
        //4、获取DoE最大样本量
        Integer maxSample = doeConfig.getMaxSample();
        //5、获取DoE参数信息
        List<DoEParam> doeParams = doeConfig.getDoEParams();

        //6、获取想定信息
        Simulation simulation = mongoTemplate.findById(doeConfig.getAttachedScenarioSig(), Simulation.class);
        if (simulation == null) {
            return ResponseResult.notFound("DoE绑定的想定不存在，请检查！");
        }


        //7、获取运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        if (runningPatterns == null || runningPatterns.isEmpty()) {
            return ResponseResult.notFound("选中的想定下没有实例，请检查！");
        }


        //8、定义为doe赋值路径参数信息列表
        List<VarSelection> varSelections = new ArrayList<>();

        //9、定义算法生成的实验列表信息
        List<ExperimentDesignUtil.Experiment> experiments = new ArrayList<>();


        //11、开始根据采样方法、分析因子、最大样本量等信息获取实验结果
        switch (factorDesign) {
            //11.1 均匀设计
            case "均匀设计":
                //11.1.1 为DoE下的输入参数信息赋值
                for (RunningPattern runningPattern : runningPatterns) {
                    String patternSigRef = runningPattern.getPatternSigRef();
                    if (patternSigRef != null) {
                        AgentRunningPattern pattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
                        //获取运行样式下的实例
                        if (pattern == null) {
                            continue;
                        }
                        List<PatternAgent> patternAgents = pattern.getPatternAgents();
                        for (PatternAgent patternAgent : patternAgents) {
                            String instanceId = patternAgent.getAgentId();

                            //获取参数路径
                            List<VarPath> agentWpkIndex = agentInstanceService.getInputVar(instanceId, simulation.getSimulationSig(), "AgentWpkIndex");


                            VarSelection varSelection = new VarSelection();
                            varSelection.setAgentId(instanceId);

                            InputVarSelection inputVar = new InputVarSelection();
                            inputVar.setAgentVarType("AgentWpkIndex");

                            inputVar.setParamPath(agentWpkIndex.get(0).getPath());
                            inputVar.setSamplingBottom(0.0);
                            inputVar.setSamplingTop((double) (agentWpkIndex.size() - 1));


                            //10、定义DoE下输入参数的列表信息
                            List<InputVarSelection> inputVarSelections = new ArrayList<InputVarSelection>();
                            inputVarSelections.add(inputVar);
                            varSelection.setInputVarSelections(inputVarSelections);
                            varSelections.add(varSelection);
                        }
                    }
                }

                //获取所有输入参数
                List<InputVarSelection> inputVarSelections = collectInputVarSelections(varSelections);


                //11.1.2 获取当前DoE下所有的因子（即输入参数信息）
                Map<String, List<InputVarSelection>> collect = inputVarSelections.stream()
                        .collect(Collectors.groupingBy(InputVarSelection::getAgentVarType));

                //11.1.3 根据因子（输出参数）以及采样方法等进行实验，获取最终的实验结果。如果DoE下只有一个因子则直接获取一个实验结果。
                if (collect.size() > 1) {
                    System.out.println(collect.size());
                    if (samplingMethod.contains("田口") || samplingMethod.contains("正交") || samplingMethod.contains("拉丁超立方")) {
                        experiments.addAll(experimentDesignUtil.taguchiMethod(collect.size(), 2));
                    } else if (samplingMethod.contains("二水平K")) {
                        experiments.addAll(experimentDesignUtil.twoLevelKFactorMethod(collect.size()));
                    } else if (samplingMethod.contains("网格全")) {
                        experiments.addAll(experimentDesignUtil.fullFactorialMethod(collect.size(), 3));
                    }
                } else {
                    ArrayList<Integer> integers = new ArrayList<>();
                    integers.add(0);
                    ExperimentDesignUtil.Experiment experiment0 = new ExperimentDesignUtil.Experiment(integers);
                    ExperimentDesignUtil.Experiment experiment1 = new ExperimentDesignUtil.Experiment(integers);
                    experiments.add(experiment0);
                    experiments.add(experiment1);
                }
                break;
            // 11.2 自由设计
            case "自由设计":
                //11.2.1 根据输入的参数信息构建DoE的输入参数(实验因子)
                List<Integer> count = new ArrayList<>();
                for (DoEParam doeParam : doeParams) {
                    //获取输入参数信息
                    String param1 = doeParam.getParam1();
                    for (RunningPattern runningPattern : runningPatterns) {
                        String patternSigRef = runningPattern.getPatternSigRef();
                        AgentRunningPattern pattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
                        //获取运行样式下的实例
                        List<PatternAgent> patternAgents = pattern.getPatternAgents();
                        for (PatternAgent patternAgent : patternAgents) {
                            String instanceId = patternAgent.getAgentId();

                            //获取参数路径
                            List<VarPath> varPaths = agentInstanceService.getInputVar(instanceId, simulation.getSimulationSig(), param1);

                            if (!varPaths.isEmpty()) {

                                VarSelection varSelection = new VarSelection();
                                varSelection.setAgentId(instanceId);

                                InputVarSelection inputVar = new InputVarSelection();
                                inputVar.setAgentVarType(param1);

                                inputVar.setParamPath(varPaths.get(0).getPath());
                                inputVar.setSamplingBottom(doeParam.getValue());
                                inputVar.setSamplingTop((double) (varPaths.size()));

                                List<InputVarSelection> inputVarSelectionList = new ArrayList<>();
                                inputVarSelectionList.add(inputVar);
                                varSelection.setInputVarSelections(inputVarSelectionList);
                                varSelections.add(varSelection);
                            }
                        }

                    }
                    count.add(0);
                }

                //11.2.2 获取实验结果
                ExperimentDesignUtil.Experiment experimentDesign = new ExperimentDesignUtil.Experiment(count);
                experiments.add(experimentDesign);
                break;
            // 11.3 相对设计
            case "相对设计":
                List<Integer> count2 = new ArrayList<>();
                //11.3.1 获取实验因子
                for (DoEParam doeParam : doeParams) {
                    //获取输入参数信息
                    String param1 = doeParam.getParam1();
                    String param2 = doeParam.getParam2();
                    for (RunningPattern runningPattern : runningPatterns) {
                        String patternSigRef = runningPattern.getPatternSigRef();
                        AgentRunningPattern pattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
                        //获取运行样式下的实例
                        List<PatternAgent> patternAgents = pattern.getPatternAgents();
                        for (PatternAgent patternAgent : patternAgents) {
                            String instanceId = patternAgent.getAgentId();

                            VarSelection varSelection = new VarSelection();
                            varSelection.setAgentId(instanceId);
                            List<InputVarSelection> newInputVarSelections = new ArrayList<>();
                            //获取参数路径
                            List<VarPath> varPaths = agentInstanceService.getInputVar(instanceId, simulation.getSimulationSig(), param1);
                            if (!varPaths.isEmpty()) {

                                InputVarSelection inputVar1 = new InputVarSelection();
                                inputVar1.setAgentVarType(param1);

                                inputVar1.setParamPath(varPaths.get(0).getPath());
                                inputVar1.setSamplingBottom(doeParam.getValue());
                                inputVar1.setSamplingTop((double) (varPaths.size()));


                                newInputVarSelections.add(inputVar1);
                            }

                            //获取参数路径
                            List<VarPath> varPaths2 = agentInstanceService.getInputVar(instanceId, simulation.getSimulationSig(), param2);

                            if (!varPaths2.isEmpty()) {

                                InputVarSelection inputVar2 = new InputVarSelection();
                                inputVar2.setAgentVarType(param2);

                                inputVar2.setParamPath(varPaths2.get(0).getPath());
                                double v = doeParam.getValue() * doeParam.getMultiple();
                                inputVar2.setSamplingBottom(v);
                                inputVar2.setSamplingTop((double) (varPaths2.size()));

                                newInputVarSelections.add(inputVar2);
                            }

                            varSelection.setInputVarSelections(newInputVarSelections);
                            varSelections.add(varSelection);
                        }

                    }
                    count2.add(0);
                    count2.add(0);
                }

                //11.3.2 获取实验结果
                ExperimentDesignUtil.Experiment experimentDesign2 = new ExperimentDesignUtil.Experiment(count2);
                experiments.add(experimentDesign2);
                break;
            default:
                break;
        }

        //12 为当前DoE设置输入参数
        doeConfig.setVarSelections(varSelections);


        //13 根据实验结果和因子信息（最大值和最小值）生成运行实例并储存
        if (experiments.size() < maxSample) {
            maxSample = experiments.size();
        }

        for (ExperimentDesignUtil.Experiment experiment : experiments) {
            System.out.println(experiment.toString());
        }


        //13.2 根据运行数量创建运行
        List<InputVarSelection> inputVarSelections = collectInputVarSelections(varSelections);
        for (int i = 0; i < maxSample; i++) {
            //13.2.x 优化: 统一在辅助方法中生成 doeResult 并计算基准比率
            ExperimentDesignUtil.Experiment experiment = experiments.get(i);
            DoeResult doeResult = buildDoeResult(experiment, inputVarSelections, doeConfig.getDoeConfigSig());
            doeInstanceService.saveDoeResult(doeResult);
        }

        //14. 保存DoE
        doeConfig.setScenarioLifecycleCtrls(simulation.getScenarioLifecycleCtrls());
        doeConfig.setScenarioName(simulation.getSimulationName());

        Audit audit = doeConfig.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit.setCreatedBy(loginUser.getUsername());

        doeConfig.setAudit(audit);
        doeConfig = mongoTemplate.save(doeConfig);

        return ResponseResult.success(doeConfig);
    }


    /**
     * * 新建只有单个运行的DoE
     *
     * @param simulationId 想定Id
     * @return 实验设计配置对象
     */
    @Override
    public DoEConfig saveOneDoe(String simulationId) {


        //生成运行实例并储存
        DoEConfig doeConfig = new DoEConfig();

        //获取想定信息
        Simulation simulation = mongoTemplate.findById(simulationId, Simulation.class);


        //在doe中设置doe关联的想定信息
        doeConfig.setAttachedScenarioSig(simulationId);
        doeConfig.setScenarioName(simulation.getSimulationName());
        doeConfig.setTopic(simulation.getSimulationName());
        doeConfig.setIsSingleton(true);

        //根据算法结果生成实验设计
        DoeResult doeResult = new DoeResult();
        doeResult.setVarSamples(new ArrayList<>());

        doeResult.setAttachedDoEConfigSig(doeConfig.getDoeConfigSig());

        doeInstanceService.saveDoeResult(doeResult);

        doeConfig.setScenarioLifecycleCtrls(simulation.getScenarioLifecycleCtrls());
        Audit audit = simulation.getAudit();

        doeConfig.setAudit(audit);
        return mongoTemplate.save(doeConfig);
    }

    /**
     * 优化: 统一处理 VarSelection -> InputVarSelection 的展平逻辑，避免多处重复代码。
     */
    private List<InputVarSelection> collectInputVarSelections(List<VarSelection> varSelections) {
        if (varSelections == null) {
            return Collections.emptyList();
        }
        return varSelections.stream()
                .filter(Objects::nonNull)
                .map(VarSelection::getInputVarSelections)
                .filter(Objects::nonNull)
                .flatMap(Collection::stream)
                .filter(Objects::nonNull)
                .distinct()
                .collect(Collectors.toList());
    }

    /**
     * 优化: 将生成 DoeResult 的逻辑封装，确保实验因子与输入参数一一对应并正确计算比率。
     */
    private DoeResult buildDoeResult(ExperimentDesignUtil.Experiment experiment,
                                     List<InputVarSelection> inputVarSelections,
                                     String doeConfigSig) {
        DoeResult doeResult = new DoeResult();
        List<VarSample> samples = new ArrayList<>();
        if (experiment == null || inputVarSelections == null || inputVarSelections.isEmpty()) {
            doeResult.setVarSamples(samples);
            doeResult.setRefValue(0.0);
            doeResult.setAttachedDoEConfigSig(doeConfigSig);
            return doeResult;
        }

        List<Integer> factors = experiment.getFactors();
        int factorSize = Math.min(factors.size(), inputVarSelections.size());
        double endRate = 0.0;
        for (int idx = 0; idx < factorSize; idx++) {
            InputVarSelection inputSelection = inputVarSelections.get(idx);
            Integer factor = factors.get(idx);
            Double samplingTopValue = inputSelection.getSamplingTop();
            Double samplingBottomValue = inputSelection.getSamplingBottom();
            double samplingTop = samplingTopValue == null ? 0.0 : samplingTopValue;
            double samplingBottom = samplingBottomValue == null ? 0.0 : samplingBottomValue;
            int factorValue = factor == null ? 0 : factor;
            double range = samplingTop - samplingBottom;
            double normalizedValue = samplingBottom + factorValue * range;

            VarSample sample = new VarSample();
            sample.setVarSelectionSig(inputSelection.getVarSelectionSig());
            List<String> varValues = new ArrayList<>();
            varValues.add(String.valueOf(normalizedValue));
            sample.setVarSampleValue(varValues);
            samples.add(sample);

            if (range != 0) {
                endRate += (normalizedValue - samplingBottom) / range;
            }
        }
        doeResult.setVarSamples(samples);
        double refValue = samples.isEmpty() ? 0.0 : endRate / samples.size();
        if (Double.isNaN(refValue) || Double.isInfinite(refValue)) {
            refValue = 0.0;
        }
        doeResult.setRefValue(refValue);
        doeResult.setAttachedDoEConfigSig(doeConfigSig);
        return doeResult;
    }

    /**
     * 向实验设计配置中添加Doe的生成周期
     *
     * @param doeConfig 实验设计配置的Id
     * @return 修改后的Doe
     */
    @Override
    public DoEConfig saveDoeLifeCycle(DoEConfig doeConfig, String userId) {
        LoginUser loginUser = getLoginUser(userId);
        Audit audit = doeConfig.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit.setUpdatedOn(TimeUtil.getCurrentTime());
        audit.setUpdatedBy(loginUser.getUsername());

        doeConfig.setAudit(audit);
        return mongoTemplate.save(doeConfig);
    }


    /**
     * * 查询所有的DoE配置
     *
     * @param pageNum  当前页
     * @param pageSize 每页显示数量
     * @return 分页查询到的Doe列表
     */
    @Override
    public Page<DoEConfig> getAllDoe(String pageNum, String pageSize, String userId) {
        LoginUser loginUser = getLoginUser(userId);
        List<String> tenantIds = loginUser.getTenantId();

        List<TenantSimulation> simulations = simulationService.getTenantAgentByTenantId(tenantIds);
        List<String> simSigs = simulations.stream()
                .map(TenantSimulation::getSimulationId)
                .collect(Collectors.toList());

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        Query query = new Query().with(pageable);
        query.addCriteria(Criteria.where("attachedScenarioSig").in(simSigs));


        // 查询分页数据
        List<DoEConfig> does = mongoTemplate.find(query, DoEConfig.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), DoEConfig.class);

        // 创建并返回Page对象
        return new PageImpl<>(does, pageable, total);
    }

    /**
     * * 根据ID查询DoE配置
     *
     * @param doeSig DoeSig
     * @return 实验设计配置对象
     */
    @Override
    public DoEConfig getDoeById(String doeSig) {
        return mongoTemplate.findById(doeSig, DoEConfig.class);
    }


    /**
     * 根据想定ID获取DoE
     *
     * @param simulationId 想定Id
     * @return 实验设计配置对象
     */
    @Override
    public DoEConfig getDoeBySimulationId(String simulationId) {

        Query query = new Query(Criteria.where("attachedScenarioSig").is(simulationId).and("isSingleton").is(true));

        return mongoTemplate.findOne(query, DoEConfig.class);
    }


    /**
     * 根据想定查询DoE
     *
     * @param simulationKey 想定Id
     * @return DoE列表
     */
    @Override
    public List<DoEConfig> getAllDoeBySimulationId(String simulationKey) {

        Query query = new Query(Criteria.where("attachedScenarioSig").is(simulationKey));

        return mongoTemplate.find(query, DoEConfig.class);
    }


    /**
     * 删除Doe
     *
     * @param doeSig DoeSig
     * @return 删除Doe是否成功
     */
    @Override
    public boolean deleteDoeById(String doeSig) {
        DoEConfig doeConfig = mongoTemplate.findById(doeSig, DoEConfig.class);
        if (doeConfig != null) {
            DeleteResult remove = mongoTemplate.remove(doeConfig);

            return remove.getDeletedCount() > 0;
        } else {
            return false;
        }
    }


    /**
     * 根据想定id上干出DoE
     *
     * @param simulationKey
     * @return
     */
    @Override
    public boolean deleteDoeBySimulationId(String simulationKey) {
        List<DoEConfig> does = getAllDoeBySimulationId(simulationKey);

        for (DoEConfig doeConfig : does) {
            String doeSig = doeConfig.getDoeConfigSig();
            List<DoeResult> instances = doeInstanceService.getAllDoeResultByConfig(doeSig);

            deleteDoeById(doeSig);
            List<String> doeInstSiglist = instances.stream()
                    .map(DoeResult::getDoeResultSignature)
                    .collect(Collectors.toList());
            doeInstanceService.deleteBatch(doeInstSiglist);
        }
        return does.size() > 0;
    }


    /**
     * 想定发布下的DoE发布
     *
     * @param simulation 想定对象
     * @return Doe发布情况
     */
    @Override
    public ResponseResult publishDoe(Simulation simulation) {
        String smiSig = simulation.getSimulationSig();

        List<String> bindTenants = simulation.getBindTenants();
        List<DoEConfig> does = new ArrayList<DoEConfig>();
        //根据想定查询DOE
        Query query = new Query(Criteria.where("attachedScenarioSig").is(smiSig));

        List<DoEConfig> doeConfigs = mongoTemplate.find(query, DoEConfig.class);

        for (DoEConfig doeConfig : doeConfigs) {
            doeConfig.setBindTenants(bindTenants);
            mongoTemplate.save(doeConfig);
            does.add(doeConfig);
        }

        return ResponseResult.success(does);
    }

    /**
     * 校验数据：
     * AgentData
     * 运行样式
     * 条令
     * doe
     *
     * @param configId 实验设计配置Id
     * @return Doe校验情况
     */
    @Override
    public Map<String, List<SchemaError>> checkData(String configId) {
        Map<String, List<SchemaError>> error = new HashMap<>();
        //获取DoE
        DoEConfig doe = getDoeById(configId);

        //获取想定信息
        ObjectMapper mapper = new ObjectMapper();
        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);


        //获取条令数据
        List<Doctrine> doctrineList = simulationService.getDoctrineBySid(simulation.getSimulationSig());
        DoctrinesDto DoctrinesDto = new DoctrinesDto();
        DoctrinesDto.setDoctrines(doctrineList);

        //校验条令
        List<SchemaError> doctrineError = schemaUtil.validateDoctrine(DoctrinesDto);
        if (!doctrineError.isEmpty()) {
            error.put(simulation.getSimulationName() + " 条令", doctrineError);
        }

        //获取想定下运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();


        //根据运行样式校验AgentData和运行样式
        for (RunningPattern pattern : runningPatterns) {
            String patternSigRef = pattern.getPatternSigRef();
            //根据id获取运行样式
            AgentRunningPattern agentPattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);

            System.out.println(agentPattern);

            //校验运行样式
            List<SchemaError> patternErrors = schemaUtil.validateAgentPattern(agentPattern);
            if (!patternErrors.isEmpty()) {
                error.put("运行样式 " + agentPattern.getPatternSig(), patternErrors);
            }
            List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
            for (PatternAgent patternAgent : patternAgents) {
                String agentId = patternAgent.getAgentId();
                Agent agent = mongoTemplate.findById(agentId, Agent.class);
                List<SchemaError> agentError = schemaUtil.validateAgent(agent);
                if (!agentError.isEmpty()) {
                    error.put(agent.getAgentKey() + " " + agent.getAgentName(), agentError);
                }
            }
        }

        //根据实验设计配置查询运行
        List<DoeResult> doeResults = doeInstanceService.getAllDoeResultByConfig(configId);

        DoEConfigDto doeConfigDto = new DoEConfigDto();

        BeanUtils.copyProperties(doe, doeConfigDto);

        for (DoeResult doeResult : doeResults) {
            doeConfigDto.setDoeResult(doeResult);
            //校验DoE数据
            List<SchemaError> doeError = schemaUtil.validateDoe(doeConfigDto);
            if (!doeError.isEmpty()) {
                error.put("DoE 下运行 " + doeResult.getDoeResultSignature(), doeError);
            }
        }


        return error;
    }


    /**
     * 导入DoE
     *
     * @param file   doe文件
     * @param userId 用户Id
     * @return 导入Doe是否成功的提示
     */
    @Override
    public ResponseResult inputDoE(MultipartFile file, String userId) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return null;
            }

            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            DoEConfig doeConfig = mapper.readValue(tempFile, DoEConfig.class);
            saveDoe(doeConfig, userId);
            doeConfig = mongoTemplate.save(doeConfig);
            return ResponseResult.success(doeConfig);
        } catch (IOException e) {
            e.printStackTrace();
            return ResponseResult.error("导入出现未知错误");
        }
    }

    /**
     * 校验DoE数据
     *
     * @param file   上传的Doe文件
     * @param userId 用户Id
     * @return Doe校验结果
     */
    @Override
    public ResponseResult checkInputDoeData(MultipartFile file, String userId) {
        try {
            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            DoEConfig doeConfig = mapper.readValue(tempFile, DoEConfig.class);
            String doeConfigSig = doeConfig.getDoeConfigSig();
            DoEConfig doe = mongoTemplate.findById(doeConfigSig, DoEConfig.class);
            if (doe != null) {
                return ResponseResult.warn("DOE已经存在，是否覆盖？");
            }
            String attachedScenarioSig = doeConfig.getAttachedScenarioSig();

            //获取想定信息
            Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);
            if (simulation == null) {
                return ResponseResult.notFound("DOE匹配的想定不存在,请先导入想定");
            }
            return ResponseResult.success("检查通过");
        } catch (Exception e) {
            return ResponseResult.error("检查失败,请联系管理员");
        }
    }

    /**
     * 判断DoE是否已经存在
     *
     * @param file 上传的Doe文件
     * @return doe是否存在提示
     */
    @Override
    public ResponseResult isDoeExist(MultipartFile file) {
        try {
            // 检查上传的文件是否为空
            if (file.isEmpty()) {
                return null;
            }

            // 将 MultipartFile 转换为临时文件
            File tempFile = File.createTempFile("temp", null);
            file.transferTo(tempFile);

            // 从临时文件中读取数据并解析为对象
            DoEConfig doeConfig = mapper.readValue(tempFile, DoEConfig.class);
            DoEConfig doe = mongoTemplate.findById(doeConfig.getDoeConfigSig(), DoEConfig.class);
            if (doe != null) {
                return ResponseResult.success("未找到已存在的DoE,可继续导入");
            } else {
                return ResponseResult.none("DoE已存在,是否需要覆盖？");
            }
        } catch (IOException e) {
            e.printStackTrace();
            return ResponseResult.error("发现未知错误！");
        }

    }

    @Override
    public DoEConfig saveInputVar(InputVarSelectionDto inputVarSelectionDto, String userId) {
        DoEConfig doe = mongoTemplate.findById(inputVarSelectionDto.getDoeSig(), DoEConfig.class);

        //获取doe中的参数选择
        List<VarSelection> varSelections = doe.getVarSelections();

        if (varSelections == null) {
            varSelections = new ArrayList<>();
        }


        final List<VarSelection> finalVarSelections = varSelections;
        VarSelection varSe = finalVarSelections.stream()
                .filter(v -> v.getAgentId().equals(inputVarSelectionDto.getAgentId()))
                .findFirst()
                .orElseGet(() -> {
                    VarSelection newVarSelection = new VarSelection();
                    newVarSelection.setAgentId(inputVarSelectionDto.getAgentId());
                    finalVarSelections.add(newVarSelection);
                    return newVarSelection;
                });

        varSelections.remove(varSe);

        List<InputVarSelection> inputVarSelections = varSe.getInputVarSelections();
        if (inputVarSelections == null) {
            inputVarSelections = new ArrayList<>();
            varSe.setInputVarSelections(inputVarSelections);
        }

        InputVarSelection inputVarSelection = new InputVarSelection();
        BeanUtils.copyProperties(inputVarSelectionDto, inputVarSelection);
        inputVarSelections.add(inputVarSelection);
        varSe.setInputVarSelections(inputVarSelections);

        varSelections.add(varSe);

        doe.setVarSelections(varSelections);

        doe = saveDoeLifeCycle(doe, userId);

        //清空该配置下的所有运行
        doeInstanceService.deleteDoeResultByConfig(inputVarSelectionDto.getDoeSig());

        //1、获取当前登录的用户信息
        LoginUser loginUser = getLoginUser(userId);
        Audit audit = doe.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit.setUpdatedBy(loginUser.getUsername());
        audit.setUpdatedOn(TimeUtil.getCurrentTime());
        doe.setAudit(audit);

        doe = mongoTemplate.save(doe, userId);

        //2、获取DOE的采样方法
        String samplingMethod = doe.getSamplingMethod();
        //3、获取DOE分析因子
        String factorDesign = doe.getFactorDesign();
        //4、获取DoE最大样本量
        Integer maxSample = doe.getMaxSample();

        //6、获取想定信息
        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);
        if (simulation == null) {
            return null;
        }


        //9、定义算法生成的实验列表信息
        List<ExperimentDesignUtil.Experiment> experiments = new ArrayList<ExperimentDesignUtil.Experiment>();


        //11、开始根据采样方法、分析因子、最大样本量等信息获取实验结果
        switch (factorDesign) {
            //11.1 均匀设计
            case "均匀设计":
                //获取所有输入参数
                inputVarSelections = varSelections.stream()
                        // 获取每个 VarSelection 中的 InputVarSelection 列表
                        .map(VarSelection::getInputVarSelections)
                        // 将多个列表合并为一个流
                        .flatMap(List::stream)
                        // 去重，确保元素唯一
                        .distinct()
                        // 收集结果为一个 List<InputVarSelection>
                        .collect(Collectors.toList());


                //11.1.2 获取当前DoE下所有的因子（即输入参数信息）
                Map<String, List<InputVarSelection>> collect = inputVarSelections.stream()
                        .collect(Collectors.groupingBy(InputVarSelection::getAgentVarType));

                //11.1.3 根据因子（输出参数）以及采样方法等进行实验，获取最终的实验结果。如果DoE下只有一个因子则直接获取一个实验结果。
                if (collect.size() > 1) {
                    if (samplingMethod.contains("田口") || samplingMethod.contains("正交") || samplingMethod.contains("拉丁超立方")) {
                        experiments.addAll(experimentDesignUtil.taguchiMethod(collect.size(), 2));
                    } else if (samplingMethod.contains("二水平K")) {
                        experiments.addAll(experimentDesignUtil.twoLevelKFactorMethod(collect.size()));
                    } else if (samplingMethod.contains("网格全")) {
                        experiments.addAll(experimentDesignUtil.fullFactorialMethod(collect.size(), 3));
                    }
                } else {
                    ArrayList<Integer> integers = new ArrayList<>();
                    integers.add(0);
                    ExperimentDesignUtil.Experiment experiment = new ExperimentDesignUtil.Experiment(integers);
                    experiments.add(experiment);
                }

                break;
            // 11.2 自由设计
            case "自由设计":
                //11.2.1 根据输入的参数信息构建DoE的输入参数(实验因子)
                List<Integer> count = new ArrayList<>();
                for (int i = 0; i < varSelections.size(); i++) {
                    count.add(i);
                }

                //11.2.2 获取实验结果
                ExperimentDesignUtil.Experiment experimentDesign = new ExperimentDesignUtil.Experiment(count);
                experiments.add(experimentDesign);
                break;
            // 11.3 相对设计
            case "相对设计":
                //11.2.1 根据输入的参数信息构建DoE的输入参数(实验因子)
                List<Integer> count2 = new ArrayList<>();
                for (int i = 0; i < varSelections.size(); i++) {
                    count2.add(i);
                }

                //11.3.2 获取实验结果
                ExperimentDesignUtil.Experiment experimentDesign2 = new ExperimentDesignUtil.Experiment(count2);
                experiments.add(experimentDesign2);
                break;
            default:
                break;
        }


        //13 根据实验结果和因子信息（最大值和最小值）生成运行实例并储存
        //13.1  获取运行数量
        if (experiments.size() < maxSample) {
            maxSample = experiments.size();
        }

        //13.2 根据运行数量创建运行
        for (int i = 0; i < maxSample; i++) {
            //13.2.1 获取生成的具体某一个实验结果
            ExperimentDesignUtil.Experiment experiment = experiments.get(i);

            //13.2.2 根据实验结果获取因素数量
            List<Integer> factors = experiment.getFactors();

            //13.2.3 根据算法结果生成DoE运行，并为DoE运行赋值
            DoeResult doeResult = new DoeResult();
            //定义每个参数的比率集合
            Double endRate = 0.0;
            for (int factor : factors) {
                // 定义参数列表
                List<VarSample> samples = new ArrayList<VarSample>();
                System.out.println("" + inputVarSelections.size());
                for (InputVarSelection inputSelection : inputVarSelections) {
                    // 获取输入参数/因子最大值和最小值.并且在该范围内随机取两个值.
                    // 最大值
                    Double samplingTop = inputSelection.getSamplingTop();
                    //最小值
                    Double samplingBottom = inputSelection.getSamplingBottom();

                    // 生成两个随机值
                    Random random = new Random();
                    Double randomValue1 = samplingBottom + (samplingTop - samplingBottom) * random.nextDouble();
                    Double randomValue2 = samplingBottom + (samplingTop - samplingBottom) * random.nextDouble();

                    // 四舍五入
                    Integer roundedValue1 = randomValue1.intValue();
                    Integer roundedValue2 = randomValue2.intValue();

                    // 根据实验结果获取最终的值
                    VarSample sample = new VarSample();
                    Integer value = Integer.valueOf(factor);
                    sample.setVarSelectionSig(inputSelection.getVarSelectionSig());
                    List<String> varValues = new ArrayList<>();
                    String endValue;
                    if (value > 0) {
                        endValue = roundedValue1.toString();
                    } else {
                        endValue = roundedValue2.toString();
                    }

                    varValues.add(endValue);
                    sample.setVarSampleValue(varValues);
                    samples.add(sample);

                    //计算比率
                    double endValueDouble = Double.parseDouble(endValue);
                    double rate = endValueDouble - samplingBottom / samplingTop - samplingBottom;
                    endRate += rate;
                }
                doeResult.setVarSamples(samples);
            }
            endRate = endRate / inputVarSelections.size();
            if (endRate.isNaN()) {
                endRate = 0.0;
            }
            doeResult.setRefValue(endRate);
            doeResult.setAttachedDoEConfigSig(doe.getDoeConfigSig());
            doeInstanceService.saveDoeResult(doeResult);
        }


        return mongoTemplate.save(doe);

    }


    /**
     * 整理当前启动的doe 运行下的数据返回给前端
     * 测试接口
     *
     * @param recordSig 实验设计配置Id
     * @return 返回的想定、Doe、Agent以及运行样式数据
     */
    @Override
    public ResponseEntity<Object> doeInstData(String recordSig) {
        System.out.println(recordSig);
        SimulationRecord record = simulationRecordService.getRecordById(recordSig);
        if (record == null) {
            return ResponseEntity.status(HttpStatus.NOT_FOUND).body("未找到实验记录");
        }
        String configId = record.getAttachedDoEConfigSig();
        DoeResult doeResult = record.getDoeResult();

        //获取DoE
        DoEConfig doe = getDoeById(configId);

        if (doe == null) {
            return ResponseEntity.status(HttpStatus.NOT_FOUND).body("DoE 未找到");
        }

        //获取想定信息
        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);

        //获取编队数据
        List<Formation> formations = simulation.getFormations();
        Formations formationsObjects = new Formations(formations);

        //获取条令数据
        List<Doctrine> doctrineList = simulationService.getDoctrineBySid(simulation.getSimulationSig());
        doctrineList.sort((o1, o2) -> CharSequence.compare(o2.getDoctSignature(), o1.getDoctSignature()));
        DoctrinesDto DoctrinesDto = new DoctrinesDto();
        DoctrinesDto.setDoctrines(doctrineList);



        //获取气象数据
        List<WeatherModel> weatherModel = simulation.getWeatherModel();


        //获取建筑数据
        List<BuildAgent> buildings = simulation.getBuildings();



        //获取想定下运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        List<AgentAndPattern> agentAndPatterns = new ArrayList<>();
        for (RunningPattern pattern : runningPatterns) {
            if (pattern == null || pattern.getPatternSigRef() == null) {
                continue;
            }
            String patternSigRef = pattern.getPatternSigRef();
            AgentListDto agentList = new AgentListDto();
            AgentRunningPattern agentPattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
            if (agentPattern != null) {
                List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
                for (PatternAgent patternAgent : patternAgents) {
                    AgentInstance agentInst = mongoTemplate.findById(patternAgent.getAgentId(), AgentInstance.class);
                    Agent agent = mongoTemplate.findById(patternAgent.getAgentKey(), Agent.class);
                    if (agentInst != null) {
                        BeanUtils.copyProperties(agentInst, agent);
                    }
                    agentList.getAgents().add(agent);
                }
            }
            AgentRunningPattern agentRunningPattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
            AgentAndPattern agentAndPattern = new AgentAndPattern(agentList,agentRunningPattern);
            agentAndPatterns.add(agentAndPattern);
        }



        DoEConfigDto doeConfigDto = new DoEConfigDto();

        BeanUtils.copyProperties(doe, doeConfigDto);
        doeConfigDto.setDoeResult(doeResult);


        List<GaeactorBuild> gaeactorBuilds = new ArrayList<>();
        if (buildings != null) {
            for (BuildAgent item : buildings) {
                GaeactorBuild build = new GaeactorBuild();
                build.setAreaId(item.getBuildAgentKey());
                build.setGeoJson(gson.toJson(item.getFeatures()));
                gaeactorBuilds.add(build);
            }
        }

        List<GaeactorWeather> gaeactorWeathers = new ArrayList<>();
        if (weatherModel != null) {
            for (WeatherModel item : weatherModel) {
                GaeactorWeather weather = new GaeactorWeather();
                weather.setAreaId(item.getWeatherModelSig());
                weather.setModelJson(gson.toJson(item));
                gaeactorWeathers.add(weather);
            }
        }

        GaeactorData gaeactorData = new GaeactorData();
        gaeactorData.setAgentAndPatterns(agentAndPatterns);
        gaeactorData.setDoeConfig(doeConfigDto);
        gaeactorData.setDoctrinesDto(DoctrinesDto);
        gaeactorData.setFormations(formationsObjects);
        gaeactorData.setBuilds(gaeactorBuilds);
        gaeactorData.setWeatherModels(gaeactorWeathers);


        ObjectMapper objectMapper = new ObjectMapper();


        Path destinationPath = Paths.get(directoryUtil.doeDir).resolve(recordSig + ".json");
        File destinationFile = destinationPath.toFile();
        try {
            if (!destinationFile.exists()) {
                // 如果文件不存在，可以返回合适的错误响应
                Files.createFile(destinationPath);
            }

            objectMapper.writeValue(destinationFile, gaeactorData);


            HttpHeaders headers = new HttpHeaders();
            // 编码packageName

            headers.setContentDispositionFormData("attachment", recordSig + ".json");
            headers.setContentType(MediaType.APPLICATION_OCTET_STREAM);
            List<String> expose = new ArrayList<>();
            expose.add("Content-Disposition");
            headers.setAccessControlExposeHeaders(expose);
            // 读取ZIP文件的二进制数据
            byte[] fileContent = Files.readAllBytes(destinationPath);


            return ResponseEntity.ok()
                    .headers(headers)
                    .body(fileContent);
        } catch (IOException e) {
            return ResponseEntity.notFound().build();
        } finally {
            System.out.println("删除文件" + destinationPath.toString());
            destinationFile.delete();
        }
    }


    /**
     * 判断当前用户是否可以启动新的DoE
     *
     * @param userId 用户Id
     * @return true/false
     */
    @Override
    public boolean canStartNewSimulation(String userId) {
        LoginUser loginUser = getLoginUser(userId);
        //获取当前用户可启动DOE的大数量
        Integer doeMaxRunNum = loginUser.getDoeMaxRunNum();

        //获取当前用户已经启动的想定记录的数量（状态为不为Unstart的）
        List<SimulationRecord> simulationRecords = simulationRecordService.getRecordByUser(userId, SimulationStatus.RUNNING);
        long count = simulationRecords.size();

        return doeMaxRunNum > count;
    }


    /**
     * * 该想定启动后对应的连接信息列表
     *
     * @param simulationSig 想定Id
     * @return 该想定启动后对应的连接信息列表
     */
    @Override
    public List<DoeInstanceConnect> getDoeRuntimeInstance(String simulationSig) {
        if (simulationSig == null) {
            return null;
        }
        return doeInstanceConnectService.getConnectBySim(simulationSig, null);
    }

    /**
     * 获取正在运行的容器的ip端口
     *
     * @param simulationSig 想定Id
     * @return 想定对应的运行的连接信息
     */
    @Override
    public void getContainerStatus(SseEmitter emitter, String simulationSig, String doeInstSig) {
        //获取想定对应的连接方式
        ScheduledExecutorService scheduler = Executors.newSingleThreadScheduledExecutor();
        scheduler.scheduleAtFixedRate(() -> {
            try {
                List<DoeInstanceConnect> doeInstanceConnect = doeInstanceConnectService.getConnectBySim(simulationSig, doeInstSig);
                emitter.send(doeInstanceConnect);
            } catch (IOException e) {
                throw new RuntimeException(e);
            }
        }, 0, 2, TimeUnit.SECONDS);
    }


    /**
     * 获取正在运行的DoE
     */
    @Override
    public List<String> getRunDoE() {
        List<DoeInstanceConnect> connects = doeInstanceConnectService.getAllConnect();
        // 获取 fieldName 字段的唯一值列表
        List<String> doeConfig = connects.stream()
                //提取 fieldName
                .map(DoeInstanceConnect::getDoeConfigSig)
                // 去重
                .distinct()
                // 转为列表
                .collect(Collectors.toList());

        return doeConfig;

    }


    /**
     * * 启动的单个想定或者单个DoE
     *
     * @param startParam 想定Id
     * @return 启动想定成功与否的提示
     */
    @Override
    @Transactional
    public ResponseResult startSimulation(StartParam startParam, String userId) {
        if (startParam == null) {
            return ResponseResult.fail("启动参数为空，请检查！");
        }
        String startType = startParam.getStartType();
        if (startType == null || startType.trim().isEmpty()) {
            return ResponseResult.fail("启动方式为空，请检查！");
        }
        if ("simulation".equals(startType)) {
            String simulationId = startParam.getSimulationId();
            if (simulationId == null || simulationId.trim().isEmpty()) {
                return ResponseResult.fail("simulationId为空，请检查！");
            }
            Set<ValidationMessage> validationMessages = validateData(simulationId);
            if (validationMessages != null) {
                return ResponseResult.fail("想定数据未通过检验", validationMessages);
            }
        } else if ("doe".equals(startType)) {
            String configId = startParam.getConfigId();
            if (configId == null || configId.trim().isEmpty()) {
                return ResponseResult.fail("doeId为空，请检查！");
            }
        } else if ("record".equals(startType)) {
            return ResponseResult.fail("直接启动记录还未上线;启动方式错误！，请检查！");
        } else {
            return ResponseResult.fail("启动方式错误，请检查！");
        }

        LinkedList<DoeProgress> progresses = new LinkedList<>();


        DoeProgress doeProgress = new DoeProgress("step_info", "初始化运行记录", 0.1);
        progresses.add(doeProgress);

        //获取用户信息
        LoginUser loginUser = getLoginUser(userId);
        if (loginUser == null) {
            return ResponseResult.fail("用户信息不存在，请重新登录！");
        }
        UserRecord userRecord = userRecordService.findByUserId(userId);
        // 如果用户第一次运行，初始化记录
        if (userRecord == null) {
            userRecord = new UserRecord(userId, loginUser.getDoeMaxRunNum());
        }
        List<DoeRecord> doeRecords = userRecord.getDoeRecord();
        if (doeRecords == null) {
            doeRecords = new ArrayList<>();
        }

        LinkedList<QueueObject> waitingQueue = userRecord.getWaitingQueue();
        if (waitingQueue == null) {
            waitingQueue = new LinkedList<>();
        }
        int doeMaxNum = userRecord.getDoeMaxNum();
        int doeRunNum = userRecord.getDoeRunNum();
        // 检查是否达到最大运行数量
        if (doeRunNum >= doeMaxNum) {
            return ResponseResult.fail("当前用户正在运行的想定数量已达到最大值，请先关闭当前运行的想定后再启动其他想定,当前排队数量：" + waitingQueue.size());
        }

        //获取启动方式
        DoEConfig doe = new DoEConfig();
        Simulation simulation = new Simulation();
        List<DoeResult> doeResults = new ArrayList<>();
        switch (startType) {
            case "simulation":
                String simulationId = startParam.getSimulationId();
                simulation = mongoTemplate.findById(simulationId, Simulation.class);
                if (simulation == null) {
                    return ResponseResult.fail("doe绑定的想定不存在，请检查！");
                }
                //获取当前运行的Doe
                simulation.setSimulationRunType(startType);
                doe = getDoeBySimulationId(simulationId);
                if (doe == null) {
                    return ResponseResult.fail("当前想定未绑定doe，请检查！");
                }
                Query query = new Query(Criteria.where("doeConfigSig").is(doe.getDoeConfigSig()));
                List<DoeInstanceConnect> connects = mongoTemplate.find(query, DoeInstanceConnect.class);
                if (connects != null && !connects.isEmpty()) {
                    return ResponseResult.fail("当前选中的doe正在运行，不能重复启动");
                }
                DoeResult doeResult = doeInstanceService.getSingletonDoeResult(doe.getDoeConfigSig());
                if (doeResult == null) {
                    return ResponseResult.fail("doe下没有实验结果！，请检查！");
                }
                doeResults.add(doeResult);
                break;
            case "doe":
                String configId = startParam.getConfigId();
                doe = getDoeById(configId);
                if (doe == null) {
                    return ResponseResult.fail("doe不存在，请检查！");
                }
                simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);
                if (simulation == null) {
                    return ResponseResult.fail("doe绑定的想定不存在，请检查！");
                }
                simulation.setSimulationRunType(startType);
                int optimizationMethod = doe.getOptimizationMethod();
                doeResults = doeInstanceService.getAllDoeResultByOm(configId, optimizationMethod);
                if (doeResults == null || doeResults.isEmpty()) {
                    return ResponseResult.fail("doe下没有实验结果，请检查！");
                }
                break;
            default:
                return ResponseResult.fail("启动方式错误，请检查！");
        }

        String doeId = doe.getDoeConfigSig();
        if (doeId == null || doeId.trim().isEmpty()) {
            return ResponseResult.fail("doe配置标识为空，请检查！");
        }

        List<String> recordSigs = new ArrayList<>();

        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        if (runningPatterns == null) {
            runningPatterns = Collections.emptyList();
        }
        long totalPatternCount = runningPatterns.stream()
                .filter(Objects::nonNull)
                .map(RunningPattern::getPatternAgentUpdates)
                .filter(Objects::nonNull)
                .mapToInt(List::size)
                .sum();

        int size = doeResults.size();

        // 查找或创建新的DoeRecord
        List<DoeRecord> finalDoeRecords = doeRecords;
        doeRecords.stream()
                .filter(Objects::nonNull)
                .filter(r -> Objects.equals(r.getDoeId(), doeId))
                .findFirst()
                .orElseGet(() -> {
                    DoeRecord newRecord = new DoeRecord();
                    newRecord.setDoeId(doeId);
                    newRecord.setDoeTotalNum(size);
                    finalDoeRecords.add(newRecord);
                    return newRecord;
                });
        userRecord.setDoeRecord(doeRecords);


        //创建队列
        String currentTime = TimeUtil.getCurrentTime("yyyyMMddHHmmss");
        String batchSig = currentTime + "_" + UniqueCode.generate();
        for (int i = 0; i < doeResults.size(); i++) {
            DoeResult doeResult = doeResults.get(i);
            //创建当前运行的想定记录
            SimulationRecord simulationRecord = new SimulationRecord();
            progressMap.put(simulationRecord.getRecordSig(), progresses);
            recordSigs.add(simulationRecord.getRecordSig());
            simulationRecord.setRecordName("运行_" + i);
            simulationRecord.setDoe(doe);
            simulationRecord.setDoeResult(doeResult);
            Audit audit = simulationRecord.getAudit();
            audit = AuditUtil.setCreateAudit(loginUser, audit);
            simulationRecord.setAudit(audit);
            simulationRecord.setRecordStatus(SimulationStatus.WAITING);
            simulationRecord.setBatchSig(batchSig);
            simulationRecord.setAttachedSimulationSig(doe.getAttachedScenarioSig());
            simulationRecord.setAttachedDoEConfigSig(doe.getDoeConfigSig());
            simulationRecord.setInstanceNum(totalPatternCount);
            simulationRecord = simulationRecordService.saveSimulationRecord(simulationRecord);

            DoeInstanceConnect connect = new DoeInstanceConnect();
            //设置连接信息
            connect.setDoeConfigSig(doe.getDoeConfigSig());
            connect.setScenarioSig(doe.getAttachedScenarioSig());
            connect.setScenarioName(simulation.getSimulationName());
            connect.setRecordSig(simulationRecord.getRecordSig());
            connect.setDoeResultSig(doeResult.getDoeResultSignature());
            connect.setRecordName(simulationRecord.getRecordName());
            connect.setStatus(SimulationStatus.STARTING);
            doeInstanceConnectService.saveConnect(connect);

            QueueObject queueObject = new QueueObject(simulationRecord.getRecordSig(), doeResult, simulation, doe, simulationRecord, connect);
            waitingQueue.add(queueObject);
        }
        userRecord.setWaitingQueue(waitingQueue);
        userRecordService.saveUserRecord(userRecord);
        Callable<Void> subscribe = new Callable<Void>() {
            @Override
            public Void call() throws Exception {
                startOneDoeInst(userId, progresses);
                return null;
            }
        };
        executorService.submit(subscribe);
        System.gc();
        if (recordSigs.isEmpty()) {
            return ResponseResult.fail("启动失败：未生成运行记录，请检查！");
        }
        return ResponseResult.success(recordSigs.get(0));
    }

    private void addProgress(@Nullable LinkedList<DoeProgress> progressList, DoeProgress progress) {
        if (progressList != null) {
            progressList.add(progress);
        }
    }

    /**
     * 启动想定
     *
     * @param userId
     * @return
     */
    private void startOneDoeInst(String userId, LinkedList<DoeProgress> progress) {
        try {
            DoeProgress doeProgress;

            UserRecord record = userRecordService.findByUserId(userId);
            if (record == null) {
                LOGGER.warn("startOneDoeInst skipped: user record not found, userId={}", userId);
                return;
            }

            LinkedList<QueueObject> waitingQueue = record.getWaitingQueue();
            if (waitingQueue == null || waitingQueue.isEmpty()) {
                return;
            }
            List<DoeRecord> doeRecords = record.getDoeRecord();
            if (doeRecords == null) {
                doeRecords = new ArrayList<>();
            }

            int doeMaxNum = record.getDoeMaxNum();
            int doeRunNum = record.getDoeRunNum();
            int size = waitingQueue.size();

            Integer runningInstanceNumMax = doeMaxNum - doeRunNum;
            if (runningInstanceNumMax <= 0) {
                return;
            }
            if (runningInstanceNumMax > size) {
                runningInstanceNumMax = size;
            }


            //获取队列中的数据
            for (int i = 0; i < runningInstanceNumMax; i++) {
                doeProgress = new DoeProgress("step_info", "准备数据", 0.2);
                addProgress(progress, doeProgress);

                QueueObject poll = waitingQueue.poll();
                if (poll == null) {
                    continue;
                }
                DoeResult doeResult = poll.getDoeResult();
                SimulationRecord simulationRecord = poll.getSimulationRecord();
                Simulation simulation = poll.getSimulation();
                DoEConfig doe = poll.getDoe();
                DoeInstanceConnect connect = poll.getConnect();
                if (doeResult == null || simulationRecord == null || simulation == null || doe == null || connect == null) {
                    LOGGER.warn("startOneDoeInst skipped invalid queue object, userId={}", userId);
                    continue;
                }
                String recordSig = simulationRecord.getRecordSig();
                String simulationId = simulation.getSimulationSig();
                String doeId = doe.getDoeConfigSig();
                if (recordSig == null || simulationId == null || doeId == null) {
                    LOGGER.warn("startOneDoeInst skipped with null key field, userId={}", userId);
                    continue;
                }
                //修改状态为启动中
                updateSimStatus(doe, simulation, simulationRecord, connect, SimulationStatus.STARTING);

                // 查找或创建新的DoeRecord
                DoeRecord doeRecord = doeRecords.stream()
                        .filter(Objects::nonNull)
                        .filter(r -> Objects.equals(r.getDoeId(), doeId))
                        .findFirst()
                        .orElse(null);
                if (doeRecord == null) {
                    LOGGER.warn("startOneDoeInst skipped: doeRecord not found, userId={}, doeId={}", userId, doeId);
                    continue;
                }

                doeRecords.remove(doeRecord);

                //获取用户在当前Doe下运行的总数
                int doeUsedNum = doeRecord.getDoeUsedNum();

                //获取想定下运行样式
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
                if (runningPatterns == null) {
                    runningPatterns = Collections.emptyList();
                }

                //获取条令数据
                List<Doctrine> doctrineList = simulationService.getDoctrineBySid(simulation.getSimulationSig());
                DoctrinesDto doctrinesDto = new DoctrinesDto();
                doctrinesDto.setDoctrines(doctrineList);

                //获取编队数据
                List<Formation> formations = simulation.getFormations();
                Formations formationsObject = new Formations(formations);

                //获取气象数据
                List<WeatherModel> weatherModel = simulation.getWeatherModel();


                //获取建筑数据
                List<BuildAgent> buildings = simulation.getBuildings();

                //创建要发送给gaeactor的doe
                DoEConfigDto doeConfigDto = new DoEConfigDto();
                BeanUtils.copyProperties(doe, doeConfigDto);


                doeConfigDto.setDoeResult(doeResult);

                try {
                    doeProgress = new DoeProgress("step_info", "分配端口", 0.3);
                    addProgress(progress, doeProgress);

                    List<ContainerPort> connectPorts = new ArrayList<>();
                    Map<String, Integer> portMap = new HashMap<>();
                    portService.getGaeactorPort(connectPorts, portMap);
                    connect.setPorts(connectPorts);


                    //gaeactor_hub_http_port
                    String url18087 = "http://" + commonUtil.privateIp + ":" + portMap.get("gaeactor_hub_http_port");
                    System.out.println("gaeactor_hub_http_port  18087   " + url18087);

                    //gaeactor_hub_manager_http_port
                    String url18088 = "http://" + commonUtil.privateIp + ":" + portMap.get("gaeactor_hub_manager_http_port");
                    System.out.println("gaeactor_hub_manager_http_port  18088   " + url18088);


                    //创建启动gaeactor的命令
                    doeProgress = new DoeProgress("step_info", "启动Gaeactor", 0.4);
                    addProgress(progress, doeProgress);

                    command.startSimpleGaeactor(recordSig, portMap, commonUtil);

                    doeProgress = new DoeProgress("step_info", "启动Gaeactor", 0.6);
                    addProgress(progress, doeProgress);


                    //判断gaeactor是否已经启动
                    boolean groupStatus = gaeactorUtil.getGroupStatus(url18088);
                    if (groupStatus) {
                        //启动gaeactor
                        ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "start", simulationId + "-" + simulation.getSimulationName());
                        gaeactorUtil.progressCtrl(progressCtrl, url18088);
                    } else {
                        updateSimStatus(doe, simulation, simulationRecord, connect, SimulationStatus.UNSTART);
                        stopGaeactor(doeResult.getDoeResultSignature());
                        doeProgress = new DoeProgress("fail", "获取gaeactor启动状态失败", 0.0);
                        addProgress(progress, doeProgress);
                    }

                    Thread.sleep(2000);

                    doeProgress = new DoeProgress("step_info", "向Gaeactor发送初始化数据到", 0.7);
                    addProgress(progress, doeProgress);
                    System.out.println("-----------------------------------------------------发送AgentData和运行样式------------------------------------------------------------------");
                    try {
                        sendAgentData(runningPatterns, url18087);
                    } catch (Exception e) {
                        LOGGER.error("发送AgentData与运行样式失败, recordSig={}", recordSig, e);
                        updateSimStatus(doe, simulation, simulationRecord, null, SimulationStatus.UNSTART);
                        stopGaeactor(doeResult.getDoeResultSignature());
                        doeProgress = new DoeProgress("fail", "发送AgentData与运行样式失败", 0.0);
                        addProgress(progress, doeProgress);
                        progressMap.remove(recordSig);
                        continue;
                    }

                    System.out.println("-----------------------------------------------------AgentData和运行样式发送完成------------------------------------------------------------------");

                    //将运行数据包发给gaeactor
                    gaeactorUtil.doctrinesConfig(doctrinesDto, url18087);


                    //发送编队编成
                    if (formations != null && !formations.isEmpty()) {
                        gaeactorUtil.formationsData(formationsObject, url18087);
                    }

                    //发送气象数据
                    if (weatherModel != null && !weatherModel.isEmpty()) {
                        System.out.println("想定下存在气象数据");
                        gaeactorUtil.WeatherData(weatherModel, url18087);
                    } else {
                        System.out.println("想定下不存在气象数据，跳过发送气象数据");
                    }

                    //发送建筑数据
                    if (buildings != null && !buildings.isEmpty()) {
                        System.out.println("想定下存在建筑数据");
                        gaeactorUtil.buildingsData(buildings, url18087);
                    } else {
                        System.out.println("想定下不存在建筑数据，跳过发送建筑数据");
                    }


                    //将运行数据包发给gaeactor
                    gaeactorUtil.experimentConfig(doeConfigDto, url18087);


                    //订阅数据
                    RedisThread thread = new RedisThread(commonUtil.privateIp, portMap.get("redis_port"), mongoTemplate, recordSig, oodaService);
                    thread.start();

                    RedisData data = new RedisData(commonUtil.privateIp, portMap.get("redis_port"), recordSig, thread);
                    GlobalVariableManager.redis.add(data);


                    updateSimStartTime(doe, userId, simulationRecord, simulation);
                    updateSimStatus(doe, simulation, simulationRecord, connect, SimulationStatus.RUNNING);


                    ++doeRunNum;
                    ++doeUsedNum;

                    doeRecord.setDoeUsedNum(doeUsedNum);
                    doeRecords.add(doeRecord);
                    record.setDoeRecord(doeRecords);
                    record.setDoeRunNum(doeRunNum);
                    doeProgress = new DoeProgress("success", "启动成功", 1.00);
                    addProgress(progress, doeProgress);
                    progressMap.remove(recordSig);

                } catch (Exception e) {
                    LOGGER.error("启动运行异常, recordSig={}", recordSig, e);
                    doeRecords.remove(doeRecord);
                    record.setDoeRecord(doeRecords);

                    updateSimStatus(doe, simulation, simulationRecord, null, SimulationStatus.FAILED);
                    stopGaeactor(recordSig);
                    doeProgress = new DoeProgress("fail", "后台发现异常信息", 0.0);
                    addProgress(progress, doeProgress);
                    progressMap.remove(recordSig);
                } finally {
                    userRecordService.saveUserRecord(record);
                }
            }
        } catch (Exception e) {
            LOGGER.error("startOneDoeInst执行异常, userId={}", userId, e);
        }
    }


    @Override
    public SseEmitter getStartSse(String recordSig) {
        // 0 表示不超时；如果担心长时间挂死，可设 5-10 分钟
        SseEmitter emitter = new SseEmitter(0L);
        LinkedList<DoeProgress> progresses = progressMap.get(recordSig);
        try {
            DoeInstanceConnect connect = mongoTemplate.findById(recordSig, DoeInstanceConnect.class);
            if (connect != null && "Running".equals(connect.getStatus())) {
                DoeProgress doeProgress = new DoeProgress("Running", "想定已经启动！", 0.0);
                emitter.send(doeProgress);
                return emitter;
            }

            if (progresses == null) {
                // recordSig 不存在，直接给一条错误并结束
                DoeProgress doeProgress = new DoeProgress("fail", "获取sse失败，recordSig为空", 0.0);
                emitter.send(doeProgress);
                return emitter;
            }
        } catch (IOException ignore) {
            emitter.completeWithError(ignore);
        }

        // 1. 先把当前已有的进度一次性推完
        synchronized (progresses) {
            progresses.forEach(p -> sendProgress(emitter, p));
        }

        // 3. 启动守护线程，持续 push 新进度
        executorService.submit(() -> {
            int next = progresses.size();   // 下一次要取的下标
            try {
                while (true) {
                    synchronized (progresses) {
                        // 没有新数据就等 500 ms
                        while (next >= progresses.size()) {
                            progresses.wait(500);
                        }
                        // 一次性把新增的全部推出去
                        while (next < progresses.size()) {
                            DoeProgress p = progresses.get(next++);
                            sendProgress(emitter, p);
                        }
                    }
                }
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                emitter.completeWithError(e);
            } finally {
                progressMap.remove(recordSig);
            }
        });

        return emitter;
    }

    /* 辅助：发送单行事件 */
    private void sendProgress(SseEmitter emitter, DoeProgress p) {
        try {
            emitter.send(p);
        } catch (IOException e) {
        }
    }

    /**
     * 根据DoE停止运行
     *
     * @param stopParam Doe Id
     * @return ResponseResult
     */
    @Override
    public void stopSimulation(StopParam stopParam, SseEmitter emitter) {
        Callable<Void> subscribe = new Callable<Void>() {
            @Override
            public Void call() throws Exception {
                DoeProgress doeProgress = null;

                try {
                    if (stopParam == null) {
                        doeProgress = new DoeProgress("fail", "停止参数为空", 0.0);
                        emitter.send(doeProgress);
                        return null;
                    }

                    Boolean isStopAll = stopParam.getIsStopAll();
                    if (isStopAll == null) {
                        doeProgress = new DoeProgress("fail", "isStopAll为空", 0.0);
                        emitter.send(doeProgress);
                        return null;
                    }
                    String configId = stopParam.getConfigId();
                    String recordSig = stopParam.getRecordSig();

                    if (isStopAll) {
                        if (configId == null || configId.trim().isEmpty()) {
                            doeProgress = new DoeProgress("fail", "doeId为空", 0.0);
                            emitter.send(doeProgress);
                            return null;
                        }
                    } else {
                        if (recordSig == null || recordSig.trim().isEmpty()) {
                            doeProgress = new DoeProgress("fail", "recordSig为空", 0.0);
                            emitter.send(doeProgress);
                            return null;
                        }
                    }


                    if (isStopAll) {
                        //获取需要关闭的DoE
                        doeProgress = new DoeProgress("step_info", "关闭doe下所有运行", 0.0);
                        emitter.send(doeProgress);
                        DoEConfig doe = mongoTemplate.findById(configId, DoEConfig.class);
                        if (doe == null) {
                            doeProgress = new DoeProgress("fail", "doe不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }

                        //获取想定
                        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);
                        if (simulation == null) {
                            doeProgress = new DoeProgress("fail", "doe绑定的想定不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }

                        //获取用户的启动记录情况
                        Audit audit = doe.getAudit();
                        String userId = audit == null ? null : audit.getStartById();
                        if (userId == null || userId.trim().isEmpty()) {
                            doeProgress = new DoeProgress("fail", "doe启动人信息缺失，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }
                        UserRecord userRecord = userRecordService.findByUserId(userId);
                        if (userRecord == null) {
                            doeProgress = new DoeProgress("fail", "用户运行记录不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }
                        LinkedList<QueueObject> waitingQueue = userRecord.getWaitingQueue();
                        if (waitingQueue == null) {
                            waitingQueue = new LinkedList<>();
                        }

                        //由于是关闭所有，所以需要获取该Doe下所有的想定运行记录进行关闭
                        List<SimulationRecord> simRecords = simulationRecordService.getRecordByDoe(doe.getDoeConfigSig());
                        if (simRecords == null) {
                            simRecords = new ArrayList<>();
                        }
                        List<String> recordSigs = simRecords.stream()
                                .filter(Objects::nonNull)
                                .map(SimulationRecord::getRecordSig)
                                .filter(Objects::nonNull)
                                .collect(Collectors.toList());

                        //从等待队列中删除该Doe下所有等待的记录
                        waitingQueue = waitingQueue.stream()
                                .filter(Objects::nonNull)
                                .filter(queueObject -> !recordSigs.contains(queueObject.getRecordSig()))
                                .collect(Collectors.toCollection(LinkedList::new));
                        userRecord.setWaitingQueue(waitingQueue);

                        //获取该Doe下正在运行的所有的连接信息
                        List<DoeInstanceConnect> connects = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), null);
                        if (connects == null) {
                            connects = new ArrayList<>();
                        }

                        //关闭线程
                        List<RedisData> redis = GlobalVariableManager.redis;
                        if (redis != null) {
                            Iterator<RedisData> redisIterator = redis.iterator();
                            while (redisIterator.hasNext()) {
                                RedisData redisData = redisIterator.next();
                                if (redisData == null) {
                                    continue;
                                }
                                if (recordSigs.contains(redisData.getRecordSig())) {
                                    if (redisData.getThread() != null) {
                                        redisData.getThread().stopSubscription();
                                    }
                                    redisIterator.remove();
                                }
                            }
                        }


                        //释放用户记录中的已经运行的数量
                        int index = userRecord.getDoeRunNum() - connects.size();
                        if (index < 0) {
                            index = 0;
                        }
                        userRecord.setDoeRunNum(index);

                        //由于是删除所有,所以需要删除用户记录中当前Doe的记录信息
                        List<DoeRecord> doeRecords = userRecord.getDoeRecord();
                        if (doeRecords == null) {
                            doeRecords = new ArrayList<>();
                        }
                        doeRecords = doeRecords.stream()
                                .filter(Objects::nonNull)
                                .filter(dr -> !Objects.equals(dr.getDoeId(), configId))
                                .collect(Collectors.toList());
                        userRecord.setDoeRecord(doeRecords);

                        //更新用户记录
                        userRecordService.saveUserRecord(userRecord);

                        //修改状态
                        simulation.setSimulationRunType("");


                        int simRecordSize = simRecords.size();
                        for (int i = 0; i < simRecords.size(); i++) {
                            SimulationRecord record = simRecords.get(i);
                            if (record == null) {
                                continue;
                            }
                            double saveRate = simRecordSize == 0 ? 0.0 : 0.9 / simRecordSize / 2;
                            doeProgress = new DoeProgress("step_info", "保存第" + (i + 1) + "个运行的评估结果和过程性数据", saveRate);
                            emitter.send(doeProgress);
                            DoeInstanceConnect connect = doeInstanceConnectService.getConnectById(record.getRecordSig());
                            if (connect == null) {
                                continue;
                            }
                            try {
                                //保存评估结果
                                EvalResult evalResult = evalResultService.saveEvalResult(connect, doe.getAttachedScenarioSig());
                                if (evalResult != null) {
                                    record.setEvalSig(evalResult.getEvalRsSig());
                                }

                                //保存回放id
                                List<ContainerPort> connectPorts = connect.getPorts();
                                String gaeactorConnectPath = connectPorts == null ? null : connectPorts.stream()
                                        .filter(port -> "gaeactor_hub_manager_http_port".equals(port.getName()))
                                        .findFirst()
                                        .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                                        .orElse(null);

                                DebugDir logDir = gaeactorUtil.getLogDir(gaeactorConnectPath);
                                if (logDir != null) {

                                    String reviewSig = logDir.getReviewsig();
                                    record.setReviewId(resolveAvailableReviewId(gaeactorConnectPath, reviewSig));

                                    //保存过程性数据路径
                                    String rootdir = logDir.getRootdir();
                                    double folderSizeInMB = FolderSizeCalculator.getFolderSizeInMB(rootdir);

                                    record.setStorageSize(folderSizeInMB);
                                    record.setRootDir(logDir.getRootdir());

                                    String processDataurl = logDir.getRootdir() + "/debugdata/gaeactor_data.db";

                                    record.setProcessDataUrl(processDataurl);
                                }

                            } catch (Exception e) {
                                LOGGER.error("保存运行结果失败, recordSig={}", record.getRecordSig(), e);
                            }
                            //关闭gaeactor
                            double stopRate = simRecordSize == 0 ? 0.0 : 0.9 / simRecordSize;
                            doeProgress = new DoeProgress("step_info", "关闭第" + (i + 1) + "个运行的评估结果和过程性数据", stopRate);
                            emitter.send(doeProgress);
                            GaeactorCommand.GaeactorStopResult stopResult = command.stopSimpleGaeactor(connect.getRecordSig(), commonUtil);
                            record.setLogUrl(stopResult.getLogPath());
                            if (!stopResult.isSuccess()) {
                                throw new IllegalStateException("stop failed for record " + connect.getRecordSig() + ": " + stopResult.getMessage());
                            }

                            updateSimStopTime(null, userId, record, null);
                            updateSimStatus(null, null, record, null, SimulationStatus.FINISHED);
                        }
                        updateSimStopTime(doe, userId, null, simulation);
                        // All-stop: recycle ports only after stop commands are done.
                        portService.setPortFalse(connects);
                        doeInstanceConnectService.removeBySim(simulation.getSimulationSig(), null);
                        updateSimStatus(doe, simulation, null, null, SimulationStatus.UNSTART);

                        //关闭gaeactor
                        doeProgress = new DoeProgress("success", "关闭成功", 1.00);
                        emitter.send(doeProgress);


                        doeProgress = new DoeProgress("success", "无等待中的运行，关闭成功！", 1.00);
                        emitter.send(doeProgress);

                    } else {
                        //获取当前想定的连接信息并进行端口回收
                        DoeInstanceConnect connect = doeInstanceConnectService.getConnectById(recordSig);
                        if (connect == null || connect.getPorts() == null) {
                            doeProgress = new DoeProgress("fail", "想定未启动，无法关闭！", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }
                        //关闭单个
                        doeProgress = new DoeProgress("step_info", "开始关闭单个运行", 0.0);
                        emitter.send(doeProgress);
                        //获取需要关闭的想定记录
                        SimulationRecord simulationRecord = simulationRecordService.getRecordById(recordSig);
                        if (simulationRecord == null) {
                            doeProgress = new DoeProgress("fail", "运行记录不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }

                        //获取Doe
                        DoEConfig doe = mongoTemplate.findById(simulationRecord.getAttachedDoEConfigSig(), DoEConfig.class);
                        if (doe == null) {
                            doeProgress = new DoeProgress("fail", "doe不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }

                        //获取想定
                        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);
                        if (simulation == null) {
                            doeProgress = new DoeProgress("fail", "想定不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }

                        //获取用户记录
                        Audit audit = doe.getAudit();
                        String userId = audit == null ? null : audit.getStartById();
                        if (userId == null || userId.trim().isEmpty()) {
                            doeProgress = new DoeProgress("fail", "doe启动人信息缺失，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }
                        UserRecord userRecord = userRecordService.findByUserId(userId);
                        if (userRecord == null) {
                            doeProgress = new DoeProgress("fail", "用户运行记录不存在，无法关闭", 1.00);
                            emitter.send(doeProgress);
                            return null;
                        }


                        //关闭线程
                        List<RedisData> redis = GlobalVariableManager.redis;
                        if (redis != null) {
                            Iterator<RedisData> redisIterator = redis.iterator();
                            while (redisIterator.hasNext()) {
                                RedisData redisData = redisIterator.next();
                                if (redisData == null) {
                                    continue;
                                }
                                if (recordSig.equals(redisData.getRecordSig())) {
                                    if (redisData.getThread() != null) {
                                        redisData.getThread().stopSubscription();
                                    }
                                    redisIterator.remove();
                                    break;
                                }
                            }
                        }


                        //保存评估结果
                        doeProgress = new DoeProgress("step_info", "保存评估结果", 0.05);
                        emitter.send(doeProgress);

                        EvalResult evalResult = evalResultService.saveEvalResult(connect, doe.getAttachedScenarioSig());
                        if (evalResult != null) {
                            simulationRecord.setEvalSig(evalResult.getEvalRsSig());
                        }

                        try {
                            //保存回放id
                            String gaeactorConnectPath = connect.getPorts().stream()
                                    .filter(port -> "gaeactor_hub_manager_http_port".equals(port.getName()))
                                    .findFirst()
                                    .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                                    .orElse(null);


                            doeProgress = new DoeProgress("step_info", "保存过程性数据", 0.1);
                            emitter.send(doeProgress);

                            DebugDir logDir = gaeactorUtil.getLogDir(gaeactorConnectPath);

                            if (logDir != null &&!logDir.equals("")) {
                                String reviewSig = logDir.getReviewsig();
                                simulationRecord.setReviewId(resolveAvailableReviewId(gaeactorConnectPath, reviewSig));

                                //保存过程性数据路径
                                String rootdir = logDir.getRootdir();
                                simulationRecord.setRootDir(rootdir);
                                double folderSizeInMB = FolderSizeCalculator.getFolderSizeInMB(rootdir);

                                simulationRecord.setStorageSize(folderSizeInMB);

                                String processDataurl = logDir.getRootdir() + "/debugdata/gaeactor_data.db";
                                simulationRecord.setProcessDataUrl(processDataurl);
                            }
                        } catch (Exception e) {
                            LOGGER.error("保存过程性数据失败, recordSig={}", recordSig, e);
                        }

                        //关闭gaeactor
                        doeProgress = new DoeProgress("step_info", "关闭Gaeactor", 0.2);
                        emitter.send(doeProgress);
                        GaeactorCommand.GaeactorStopResult stopResult = command.stopSimpleGaeactor(connect.getRecordSig(), commonUtil);
                        simulationRecord.setLogUrl(stopResult.getLogPath());
                        if (!stopResult.isSuccess()) {
                            throw new IllegalStateException("stop failed for record " + connect.getRecordSig() + ": " + stopResult.getMessage());
                        }

                        List<DoeInstanceConnect> connects = new ArrayList<>();
                        connects.add(connect);

                        doeProgress = new DoeProgress("step_info", "回收端口", 0.3);
                        emitter.send(doeProgress);
                        portService.setPortFalse(connects);
                        doeInstanceConnectService.removeBySim(simulation.getSimulationSig(), recordSig);
                        // Remove connect doc early so frontend won't keep reconnecting a stopped record.


                        //修改用户记录中的用户运行数量
                        int index = userRecord.getDoeRunNum() - 1;
                        if (index < 0) {
                            index = 0;
                        }
                        userRecord.setDoeRunNum(index);

                        //判断是否需要删除用户记录中的Doe
                        String doeId = doe.getDoeConfigSig();
                        List<DoeRecord> doeRecords = userRecord.getDoeRecord();
                        if (doeRecords == null) {
                            doeRecords = new ArrayList<>();
                        }
                        DoeRecord doeRecord = doeRecords.stream()
                                .filter(Objects::nonNull)
                                .filter(dr -> Objects.equals(dr.getDoeId(), doeId))
                                .findFirst()
                                .orElse(null);
                        if (doeRecord != null && doeRecord.getDoeUsedNum() >= doeRecord.getDoeTotalNum()) {
                            //当前结束的是Doe中最后一条记录，需要删除Doe记录
                            doeRecords.remove(doeRecord);
                            userRecord.setDoeRecord(doeRecords);
                            updateSimStatus(doe, simulation, null, null, SimulationStatus.UNSTART);
                        }


                        doeProgress = new DoeProgress("step_info", "重置状态", 0.9);
                        emitter.send(doeProgress);

                        //Doe中还有等待的记录，需继续运行
                        updateSimStopTime(null, userId, simulationRecord, null);
                        updateSimStatus(null, null, simulationRecord, null, SimulationStatus.FINISHED);

                        //更新用户记录
                        userRecordService.saveUserRecord(userRecord);

                        LinkedList<QueueObject> waitingQueue = userRecord.getWaitingQueue();
                        if (waitingQueue == null || waitingQueue.isEmpty()) {
                            doeProgress = new DoeProgress("success", "无等待中的运行，关闭成功！", 1.00);
                            emitter.send(doeProgress);
                        } else {
                            doeProgress = new DoeProgress("success", "关闭成功，继续启动等待中的运行！", 1.00);
                            emitter.send(doeProgress);

                            // 异步处理不同类型的请求
                            Callable<Void> subscribe = new Callable<Void>() {
                                @Override
                                public Void call() throws Exception {
                                    //关闭成功，继续启动队列中的
                                    startOneDoeInst(userId, null);
                                    return null;
                                }
                            };
                            executorService.submit(subscribe);
                        }

                    }
                } catch (Exception e) {
                    LOGGER.error("stopSimulation执行异常, stopParam={}", stopParam, e);
                    doeProgress = new DoeProgress("fail", "关闭失败！", 1.00);
                    try {
                        emitter.send(doeProgress);
                    } catch (IOException ex) {
                        LOGGER.error("发送关闭失败SSE消息异常", ex);
                    }
                } finally {
                    // 清理内存和缓存
                    try {
                        emitter.complete();
                        // 强制垃圾回收
                        System.gc();
                        System.runFinalization();

                        // 清理日志上下文
                        LogContext.clear();
                        System.out.println("内存和缓存清理完成");
                    } catch (Exception e) {
                        LOGGER.error("清理内存和缓存时发生错误: {}", e.getMessage(), e);
                    }
                }
                return null;
            }
        };
        executorService.submit(subscribe);
    }


    /**
     * 运行时导入装备
     *
     * @param agentId 实例Id
     * @return 添加结果提示
     */
    @Override
    public String appendAgentInstRunning(String agentId, String simulationSig) {
        try {
            List<DoeInstanceConnect> containerStatus = doeInstanceConnectService.getConnectBySim(simulationSig, null);

            for (DoeInstanceConnect doeInstanceConnect : containerStatus) {
                //获取端口
                List<ContainerPort> ports = doeInstanceConnect.getPorts();
                ContainerPort containerPort = ports.get(0);
                Integer hostPort = containerPort.getHostPort();

                //获取运行Id
                String doeConfigSig = doeInstanceConnect.getDoeConfigSig();
                String recordSig = doeInstanceConnect.getRecordSig();
                System.out.println("-----------------------------------------------------发送AgentData和运行样式------------------------------------------------------------------");
                String url = "http://" + commonUtil.privateIp + ":" + hostPort + File.separator;
                agentService.sendNewAgentToGaeactor(agentId, url);
                agentRunningPatternService.createPatternSendGaeactor(agentId, url, simulationSig);
//                Thread.sleep(5000);

                System.out.println("-----------------------------------------------------启动" + doeConfigSig + "下的" + recordSig + "------------------------------------------------------------------");
                Experiment experiment = new Experiment(doeConfigSig, recordSig);
                gaeactorUtil.experimentStart(experiment, url);
            }

        } catch (InterruptedException e) {
            throw new RuntimeException(e);
        } catch (Exception e) {
            throw new RuntimeException(e);
        }

        return "添加成功";
    }

    @Override
    public ResponseResult pauseSimulation(CtrlParam ctrlParam) {
        boolean ctrlDoe = ctrlParam.isCtrlDoe();
        String doeSig = ctrlParam.getDoeSig();
        String recordSig = ctrlParam.getRecordSig();
        try {
            if (ctrlDoe) {
                DoEConfig doe = mongoTemplate.findById(doeSig, DoEConfig.class);
                Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);

                ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "pause", doe.getAttachedScenarioSig());

                List<DoeInstanceConnect> containerStatus = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), null);
                for (DoeInstanceConnect doeInstanceConnect : containerStatus) {
                    List<ContainerPort> ports = doeInstanceConnect.getPorts();
                    for (ContainerPort port : ports) {
                        if (port.getContainerPort() == 18088) {
                            //暂停gaeactor
                            gaeactorUtil.progressCtrl(progressCtrl, "http://" + commonUtil.privateIp + ":" + port.getHostPort());
                            doeInstanceConnect.setStatus(SimulationStatus.PAUSED);
                            doeInstanceConnectService.saveConnect(doeInstanceConnect);
                        }
                    }
                    recordSig = doeInstanceConnect.getRecordSig();
                    SimulationRecord record = simulationRecordService.getRecordById(recordSig);


                    updateSimStatus(doe, simulation, record, null, SimulationStatus.PAUSED);
                }
                return ResponseResult.success("暂停成功");
            } else {
                SimulationRecord record = simulationRecordService.getRecordById(recordSig);

                DoEConfig doe = mongoTemplate.findById(record.getAttachedDoEConfigSig(), DoEConfig.class);

                Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);

                List<DoeInstanceConnect> connects = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), recordSig);

                DoeInstanceConnect connect = connects.get(0);


                String gaeactorConnectPath = connect.getPorts().stream()
                        .filter(port -> "gaeactor_hub_manager_http_port".equals(port.getName()))
                        .findFirst()
                        .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                        .orElse(null);


                //暂停gaeactor
                ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "pause", doe.getAttachedScenarioSig());
                gaeactorUtil.progressCtrl(progressCtrl, gaeactorConnectPath);

                updateSimStatus(doe, simulation, record, connects.get(0), SimulationStatus.PAUSED);
                return ResponseResult.success("暂停成功");
            }
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }


    /**
     * 重启一个运行样式
     *
     * @param ctrlParam Doe运行对应的端口
     * @return ResponseResult
     */
    @Override
    public ResponseResult resumeSimulation(CtrlParam ctrlParam) {
        boolean ctrlDoe = ctrlParam.isCtrlDoe();
        String doeSig = ctrlParam.getDoeSig();
        String recordSig = ctrlParam.getRecordSig();
        try {
            if (ctrlDoe) {
                DoEConfig doe = mongoTemplate.findById(doeSig, DoEConfig.class);
                Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);


                List<DoeInstanceConnect> containerStatus = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), null);
                for (DoeInstanceConnect connect : containerStatus) {
                    String gaeactorConnectPath = connect.getPorts().stream()
                            .filter(port -> "gaeactor_hub_manager_http_port".equals(port.getName()))
                            .findFirst()
                            .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                            .orElse(null);
                    recordSig = connect.getRecordSig();

                    //暂停gaeactor
                    ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "resume", doe.getAttachedScenarioSig());
                    gaeactorUtil.progressCtrl(progressCtrl, gaeactorConnectPath);

                    SimulationRecord record = simulationRecordService.getRecordById(recordSig);
                    updateSimStatus(doe, simulation, record, null, SimulationStatus.RUNNING);
                }
                return ResponseResult.success("重启成功");
            } else {
                SimulationRecord record = simulationRecordService.getRecordById(recordSig);

                DoEConfig doe = mongoTemplate.findById(record.getAttachedDoEConfigSig(), DoEConfig.class);

                Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);

                List<DoeInstanceConnect> connects = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), recordSig);


                DoeInstanceConnect connect = connects.get(0);
                String gaeactorConnectPath = connect.getPorts().stream()
                        .filter(port -> "gaeactor_hub_manager_http_port".equals(port.getName()))
                        .findFirst()
                        .map(port -> "http://" + port.getPrivateIP() + ":" + port.getHostPort())
                        .orElse(null);


                //暂停gaeactor
                ProgressCtrl progressCtrl = new ProgressCtrl("processctrl", "resume", doe.getAttachedScenarioSig());
                gaeactorUtil.progressCtrl(progressCtrl, gaeactorConnectPath);

                updateSimStatus(doe, simulation, record, connects.get(0), SimulationStatus.RUNNING);
                return ResponseResult.success("重启成功");
            }
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }


    public Set<ValidationMessage> validateData(String simulationSig) {
        //根据想定id获取所有的运行样式
        System.out.println(simulationSig);
        Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);
        //校验想定数据
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<String> runningPatternSigs = runningPatterns.stream()
                .map(RunningPattern::getPatternSigRef)
                .collect(Collectors.toList());

        //根据想定id获取所有的实例
        Query query = new Query(Criteria.where("patternSig").in(runningPatternSigs));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query, AgentRunningPattern.class);

        //检验运行样式

        List<String> agentKeys = agentRunningPatterns.stream()
                .flatMap(pattern -> pattern.getPatternAgents().stream())
                .map(PatternAgent::getAgentKey)
                .collect(Collectors.toList());

        //根据想定id获取所有的Agent
        Query agentQuery = new Query(Criteria.where("agentKey").in(agentKeys));
        List<Agent> agents = mongoTemplate.find(agentQuery, Agent.class);

        Set<ValidationMessage> validate = agentSchemaUtil.validateAgent(agents);
        if (validate != null) {
            return validate;
        }

        //校验Agent
        return null;
    }


    /**
     * 获取想定或者doe启动后的连接信息
     * @param simulationSig
     * @param recordSig
     * @return
     */
    @Override
    public ResponseResult getSimulationPort(String simulationSig, String recordSig) {
        List<DoeInstanceConnect> doeInstanceConnect = doeInstanceConnectService.getConnectBySim(simulationSig, recordSig);
        return ResponseResult.success(doeInstanceConnect);
    }


    /**
     * 停止Doe公共函数
     *
     * @param recordSig
     * @return
     */
    private @Nullable Void stopGaeactor(String recordSig) {

        SimulationRecord record = simulationRecordService.getRecordById(recordSig);

        DoEConfig doe = mongoTemplate.findById(record.getAttachedDoEConfigSig(), DoEConfig.class);

        List<SimulationRecord> simRecords = simulationRecordService.getRecordByDoe(doe.getDoeConfigSig());


        Simulation simulation = mongoTemplate.findById(doe.getAttachedScenarioSig(), Simulation.class);

        updateSimStatus(doe, simulation, record, null, SimulationStatus.STOPPING);

        List<DoeInstanceConnect> connect = doeInstanceConnectService.getConnectBySim(doe.getAttachedScenarioSig(), recordSig);

        boolean stopped = false;
        try {
            GaeactorCommand.GaeactorStopResult stopResult = command.stopSimpleGaeactor(recordSig, commonUtil);
            stopped = stopResult.isSuccess();
            if (!stopped) {
                throw new IllegalStateException("stop failed for record " + recordSig + ": " + stopResult.getMessage());
            }

            //关闭线程
            List<RedisData> redis = GlobalVariableManager.redis;

            RedisData removeRedis = null;

            for (RedisData redisData : redis) {
                if (redisData == null) {
                    continue;
                }
                if (redisData.getRecordSig().equals(recordSig)) {
                    removeRedis = redisData;
                    if (redisData.getThread() != null) {
                        redisData.getThread().stopSubscription();
                    }
                }
            }

            GlobalVariableManager.redis.remove(removeRedis);

        } finally {
            if (stopped) {
                simulation.setSimulationRunType("");
                for (SimulationRecord simRecord : simRecords) {
                    updateSimStatus(null, null, simRecord, null, SimulationStatus.FAILED);
                }
                updateSimStatus(doe, simulation, null, null, SimulationStatus.UNSTART);
                doeInstanceConnectService.removeBySim(simulation.getSimulationSig(), null);
            }
        }
        return null;
    }


    /**
     * 发送AgentData与运行样式给Gaeactor
     *
     * @param runningPatterns
     * @param url18087
     * @throws Exception
     */
    private String sendAgentData(List<RunningPattern> runningPatterns, String url18087) throws Exception {
        String result = "发送成功！";
        for (RunningPattern pattern : runningPatterns) {
            if (pattern == null || pattern.getPatternSigRef() == null) {
                continue;
            }
            String patternSigRef = pattern.getPatternSigRef();
            AgentListDto agentList = new AgentListDto();
            AgentRunningPattern agentPattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
            if (agentPattern != null) {
                List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
                for (PatternAgent patternAgent : patternAgents) {
                    AgentInstance agentInst = mongoTemplate.findById(patternAgent.getAgentId(), AgentInstance.class);
                    Agent agent = mongoTemplate.findById(patternAgent.getAgentKey(), Agent.class);
                    if (agentInst != null) {
                        BeanUtils.copyProperties(agentInst, agent);
                    }
                    agentList.getAgents().add(agent);
                }
            }
            gaeactorUtil.agentData(agentList, url18087);
            AgentRunningPattern agentRunningPattern = mongoTemplate.findById(patternSigRef, AgentRunningPattern.class);
            gaeactorUtil.runtimeData(agentRunningPattern, url18087);
        }
        return result;
    }

    private String resolveAvailableReviewId(String gaeactorConnectPath, String reviewSig) {
        if (gaeactorConnectPath == null || reviewSig == null || reviewSig.trim().isEmpty()) {
            return null;
        }

        try {
            List<Review> reviews = GaeactorUtil.getReviewList(gaeactorConnectPath);
            if (ReviewServiceImpl.hasReviewData(reviews, reviewSig)) {
                return reviewSig;
            }
            LOGGER.warn("Review data was not produced; review entry will stay unavailable. reviewSig={}, url={}",
                    reviewSig, gaeactorConnectPath);
        } catch (Exception e) {
            LOGGER.warn("Could not verify review data; review entry will stay unavailable. reviewSig={}, url={}",
                    reviewSig, gaeactorConnectPath, e);
        }
        return null;
    }


    /**
     * 修改想定状态
     *
     * @param doe        实验设计配置
     * @param simulation 想定
     * @param record     批次
     * @param status     状态
     */
    private void updateSimStatus(DoEConfig doe, Simulation simulation, SimulationRecord record, DoeInstanceConnect
            connect, String status) {
        //修改DoE状态
        if (doe != null) {
            doe.setDoeStatus(status);
            mongoTemplate.save(doe);
        }

        //修改想定状态
        if (simulation != null) {
            simulation.setSimulationStatus(status);
            mongoTemplate.save(simulation, "Simulation");
        }


        //修改连接状态
        if (connect != null) {
            connect.setStatus(status);
            doeInstanceConnectService.saveConnect(connect);
        }

        //修改想定运行记录状态
        if (record != null) {
            record.setRecordStatus(status);
            simulationRecordService.saveSimulationRecord(record);
        }

    }

    /**
     * 修改想定启动时间
     *
     * @param doe        实验设计配置
     * @param userId     当前登录的用户Id
     * @param record     批次信息
     * @param simulation 想定信息
     */
    private void updateSimStartTime(DoEConfig doe, String userId, SimulationRecord record, Simulation simulation) {
        //获取用户信息
        LoginUser loginUser = getLoginUser(userId);
        //修改DoE
        if (doe != null) {
            Audit audit = doe.getAudit();
            audit = AuditUtil.setStartAudit(loginUser, audit);
            doe.setAudit(audit);
        }

        //储存DoE批次信息
        if (record != null) {
            Audit copyAudit = record.getAudit();
            copyAudit = AuditUtil.setCreateAudit(loginUser, copyAudit);
            copyAudit = AuditUtil.setStartAudit(loginUser, copyAudit);
            record.setAudit(copyAudit);
        }

        //保存想定状态
        if (simulation != null) {
            Audit simAudit = simulation.getAudit();
            simAudit = AuditUtil.setStartAudit(loginUser, simAudit);
            simulation.setAudit(simAudit);
        }
    }

    /**
     * 修改想定启动时间
     *
     * @param doe        实验设计配置
     * @param userId     当前登录的用户Id
     * @param record     批次信息
     * @param simulation 想定信息
     */
    private void updateSimStopTime(DoEConfig doe, String userId, SimulationRecord record, Simulation simulation) {
        //获取用户信息
        LoginUser loginUser = getLoginUser(userId);
        //修改DoE
        if (doe != null) {
            Audit audit = doe.getAudit();
            audit = AuditUtil.setStopAudit(loginUser, audit);
            doe.setAudit(audit);
        }

        //储存DoE批次信息
        if (record != null) {
            Audit copyAudit = record.getAudit();
            copyAudit = AuditUtil.setStopAudit(loginUser, copyAudit);
            record.setAudit(copyAudit);
        }

        //保存想定状态
        if (simulation != null) {
            Audit simAudit = simulation.getAudit();
            simAudit = AuditUtil.setStopAudit(loginUser, simAudit);
            simulation.setAudit(simAudit);
        }
    }
}
