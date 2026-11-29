package com.gaea.service.agent.impl;

import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.dataformat.xml.XmlMapper;
import com.gaea.agent.dto.MergeSimulationDto;
import com.gaea.agent.pojo.Action;
import com.gaea.agent.pojo.Agent;
import com.gaea.agent.pojo.Doctrine;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.FormationMemberDto;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.annotation.LogMethodOperation;
import com.gaea.aop.FieldChange;
import com.gaea.build.BuildAgent;
import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.FileNameConflictResolver;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.doe.pojo.DoEConfig;
import com.gaea.elevation.pojo.ElevationAsset;
import com.gaea.log.Module;
import com.gaea.log.ModuleAction;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.service.agent.*;
import com.gaea.service.doe.DoeConfigService;
import com.gaea.simulation.dto.ExportSimulation;
import com.gaea.simulation.dto.ExportSimulationList;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.simulation.pojo.WeatherModel;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.TenantSimulation;
import com.gaea.user.vo.VersionData;
import com.gaea.util.CommonUtil;
import com.gaea.util.DirectoryUtil;
import com.gaea.util.ExportUtil;
import com.gaea.util.VersionUtil;
import com.gaea.util.model.DownloadAndPak;
import com.gaea.util.model.MinioAssetUrlResolver;
import com.gaea.util.model.ModelMinioUtils;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.*;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Service;

import java.io.*;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.*;
import java.util.stream.Collectors;

/**
 * @Author lrr
 * @Date 2024 /1/27 18:07
 */
@Service
public class SimulationServiceImpl implements SimulationService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private AgentInstanceService agentInstanceService;
    @Autowired
    private AgentRunningPatternServiceImpl agentRunningPatternService;
    @Autowired
    private AgentService agentService;
    @Autowired
    private FormationService formationService;
    @Autowired
    private TenantSimulationService tenantSimulationService;
    @Autowired
    private DoeConfigService doeConfigService;
    @Autowired
    private ExportUtil exportUtil;
    @Autowired
    private FieldChange fieldChange;
    @Autowired
    private DirectoryUtil directoryUtil;

    @Autowired
    private VersionUtil versionUtil;

    @Autowired
    private DownloadAndPak downloadAndPak;

    ObjectMapper mappers = new ObjectMapper();
    @Autowired
    private ModelMinioUtils modelMinioUtils;

    @Autowired
    private MinioAssetUrlResolver assetUrlResolver;


    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }

    /**
     * 添加体系推演对象
     *
     * @param simulation
     * @return
     */
    @Override
    public Simulation saveSimulation(Simulation simulation) {
        List<DoEConfig> does = doeConfigService.getAllDoeBySimulationId(simulation.getSimulationSig());
        for (DoEConfig doe : does) {
            doe.setAttachedScenarioSig(simulation.getSimulationSig());
            doe.setScenarioName(simulation.getSimulationName());
            doe.setScenarioLifecycleCtrls(simulation.getScenarioLifecycleCtrls());
            doeConfigService.update(doe);
        }
        return mongoTemplate.save(simulation);
    }

    @Override
    public Simulation saveWeatherModel(String simulationSig, WeatherModel weatherModel) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return null;
        }
        List<WeatherModel> weatherModels = simulation.getWeatherModel();
        if (weatherModels == null) {
            weatherModels = new ArrayList<>();
        }

        weatherModels.add(weatherModel);
        simulation.setWeatherModel(weatherModels);
        return saveSimulation(simulation);
    }

    @Override
    public Simulation updateWeatherModel(String simulationSig, WeatherModel weatherModel) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return null;
        }
        List<WeatherModel> weatherModels = simulation.getWeatherModel();
        if (weatherModels == null || weatherModels.isEmpty()) {
            return null;
        }
        boolean updated = false;
        for (int i = 0; i < weatherModels.size(); i++) {
            WeatherModel current = weatherModels.get(i);
            if (Objects.equals(current.getWeatherModelSig(), weatherModel.getWeatherModelSig())) {
                weatherModels.set(i, weatherModel);
                updated = true;
                break;
            }
        }
        if (!updated) {
            return null;
        }
        simulation.setWeatherModel(weatherModels);
        return saveSimulation(simulation);
    }

    @Override
    public Simulation deleteWeatherModel(String simulationSig, String weatherModelSig) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return null;
        }
        List<WeatherModel> weatherModels = simulation.getWeatherModel();
        if (weatherModels == null || weatherModels.isEmpty()) {
            return null;
        }
        boolean removed = weatherModels.removeIf(model -> Objects.equals(model.getWeatherModelSig(), weatherModelSig));
        if (!removed) {
            return null;
        }
        simulation.setWeatherModel(weatherModels);
        return saveSimulation(simulation);
    }

    /**
     * 添加体系推演对象
     *
     * @param simulation
     * @return
     */
    private Simulation saveSimulationWithName(Simulation simulation) {
        String simulationName = simulation.getSimulationName();

        //根据想定名称查询当前想定下所有副本编号
        Query query = new Query(Criteria.where("simulationName").regex("^" + simulationName).and("simulationTag").ne(1));
        query.fields().include("simulationName");
        List<Simulation> simulations = mongoTemplate.find(query, Simulation.class);
        List<String> names = simulations.stream()
                .map(Simulation::getSimulationName)
                .collect(Collectors.toList());


        // 获取可用的副本编号
        String newName = FileNameConflictResolver.generateUniqueFileName(simulationName, names);
        simulation.setSimulationName(newName);

        return mongoTemplate.save(simulation);
    }


    /**
     * 分页查询所有的体系推演对象
     *
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<Simulation> getAllSimulation(String pageNum, String pageSize, String status, String order, String userId, String findUserId, String simulationName,Integer simulationTag,String businessType) {
        //获取租户信息
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();
        List<TenantSimulation> tenantSims = tenantSimulationService.getRelationByTenant(tenantIds);
        List<String> simIdList = tenantSims.stream()
                .map(TenantSimulation::getSimulationId)
                .collect(Collectors.toList());

        HashSet<String> simIds = new HashSet<>(simIdList);

        Sort.Direction direction = Sort.Direction.ASC; // 默认为正序
        if (order != null && order.equalsIgnoreCase("desc")) {
            direction = Sort.Direction.DESC; // 如果排序规则为desc，则设置为倒序
        }

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize), direction, "simulationSig");
        Query query = new Query().with(pageable);


        if (status != null && !status.equals("") && !status.equals("null")) {
            //设置查询条件
            query.addCriteria(Criteria.where("simulationStatus").is(status));
        }

        if (findUserId != null && !findUserId.equals("")) {
            query.addCriteria(Criteria.where("audit.createdById").is(findUserId));
        }

        if (simulationName != null && !simulationName.equals("")) {
            query.addCriteria(Criteria.where("simulationName").regex(".*" + simulationName + ".*"));
        }

        if (simulationTag != null && !simulationTag.equals("")) {
            query.addCriteria(Criteria.where("simulationTag").is(simulationTag));
        }else{
            query.addCriteria(Criteria.where("simulationTag").isNull());
        }

        
        if (businessType != null && !businessType.equals("")) {
            query.addCriteria(Criteria.where("businessType").is(businessType));
        }
        query.addCriteria(Criteria.where("_id").in(simIds));

        // 查询分页数据
        List<Simulation> simulations = mongoTemplate.find(query, Simulation.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), Simulation.class);

        // 创建并返回Page对象
        return new PageImpl<>(simulations, pageable, total);
    }


    /**
     * 根据id查询体系推演对象
     *
     * @param key
     * @return
     */
    @Override
    public Simulation getSimulationById(String key) {
        return mongoTemplate.findById(key, Simulation.class);
    }

    /**
     * 根据id删除
     *
     * @param key
     */
    @Override
    public void deleteSimulationById(String key) {
        Simulation simulation = mongoTemplate.findById(key, Simulation.class);
        //获取想定下的运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<String> collect = runningPatterns.stream().map(RunningPattern::getPatternSigRef).collect(Collectors.toList());
        //删除运行样式
        agentRunningPatternService.deleteBatchAgentRunningPattern(collect);
        //删除想定对应的所有DoE
        doeConfigService.deleteDoeBySimulationId(key);
        // 删除Simulation
        mongoTemplate.remove(simulation);
    }

    /**
     * 获取想定导出的数据
     *
     * @param simulation
     * @return
     */
    @Override
    public ExportSimulation getAgentInstAndPattern(Simulation simulation, String simulationUrl, String zipName) {

        //获取实例
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<RunningPattern> exportRunningPatterns = new ArrayList<>(runningPatterns);
        ExportSimulation exportSimulation = new ExportSimulation();


        if (runningPatterns != null) {

            //获取运行样式下的实例和运行样式
            Set<AgentRunningPattern> agentRunningPatterns = new HashSet<>();
            Set<AgentInstance> agentInstance = new HashSet<>();
            Set<Agent> agents = new HashSet<>();

            for (RunningPattern runningPattern : runningPatterns) {
                if (runningPattern == null || runningPattern.getPatternSigRef() == null) {
                    continue;
                }
                AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(runningPattern.getPatternSigRef());

                if (agentPattern == null) {
                    exportRunningPatterns.remove(runningPattern);
                    continue;
                }
                agentRunningPatterns.add(agentPattern);

                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                List<String> instList = patternAgentUpdates.stream()
                        .map(PatternAgentUpdate::getPatternAgentInstId)
                        .collect(Collectors.toList());

                for (String instId : instList) {
                    AgentInstance instance = agentInstanceService.getAgentInstById(instId);
                    if (instance != null) {
                        agentInstance.add(instance);
                    }
                }
            }

            List<String> agentKeys = agentInstance.stream()
                    .map(agentInst -> agentInst.getAgentKey())
                    .collect(Collectors.toList());

            for (String agentkey : agentKeys) {
                //根据实例查询AgentData
                Agent agent = agentService.getAgent(agentkey);
                String agentName = agent.getAgentName();
                String safeAgentName = agentName.replaceAll("[<>:\"/\\\\|?*]", "");

                List<Action> axns = agent.getAxns();

                axns.forEach(url -> {
                    Optional.ofNullable(url).ifPresent(u -> {
                        try {
                            System.out.println(u.getAxnIcon());
                            String axnName = u.getAxnName();
                            String axnIcon = assetUrlResolver.resolveUrl(u.getAxnIcon());
                            URL axnUrl = new URL(axnIcon);
                            String path = axnUrl.getPath();
                            String fileNameWithExtension = path.substring(path.lastIndexOf('/') + 1);
                            exportUtil.download(simulationUrl, zipName, simulation.getSimulationName(), safeAgentName, fileNameWithExtension, axnIcon);
                            u.setAxnIcon(zipName + "/" + simulation.getSimulationName() + "/" + safeAgentName.trim() + "/" + fileNameWithExtension);
                        } catch (IOException e) {
                            u.setAxnIcon("");
                        }
                    });
                });

                Model model = agent.getModel();
                if (model != null) {
                    // 修改各种路径
                    List<ModelUrl> urlsToUpdate = Arrays.asList(
                            model.getDimModelUrls(),
                            Collections.singletonList(model.getIcon()),
                            Collections.singletonList(model.getMapIconUrl()),
                            Collections.singletonList(model.getPakUrl()),
                            Collections.singletonList(model.getThumbnail())
                    ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());


                    urlsToUpdate.forEach(url -> {
                        Optional.ofNullable(url).ifPresent(u -> {
                            try {
                                exportUtil.download(
                                        simulationUrl,
                                        zipName,
                                        simulation.getSimulationName(),
                                        safeAgentName,
                                        u.getOssSig(),
                                        assetUrlResolver.resolveUrl(u.getUrl())
                                );
                                u.setUrl(zipName + "/" + simulation.getSimulationName() + "/" + safeAgentName.trim() + "/" + u.getOssSig());
                            } catch (IOException e) {
                                u.setUrl("");
                            }
                        });
                    });
                }
                agent.setModel(model);

                agents.add(agent);
            }

            exportSimulation.setAgentRunningPatterns(agentRunningPatterns);
            exportSimulation.setAgentInstances(agentInstance);
            exportSimulation.setAgents(agents);
            exportRunningPatterns = exportRunningPatterns.stream()
                    .filter(runningPattern -> runningPattern.getPatternSigRef() != null && !runningPattern.getPatternSigRef().isEmpty())
                    .collect(Collectors.toList());
            simulation.setRunningPatterns(exportRunningPatterns);
            exportSimulation.setSimulation(simulation);
        }

        return exportSimulation;

    }


    /**
     * 想定导入
     *
     * @param unzipUrl
     * @return
     */
    @Override
    @LogMethodOperation(action = ModuleAction.IMPORT, module = Module.SIMULATION)
    public ResponseResult inputSimulation(String unzipUrl, String userId) throws IOException {
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();


        // 创建XmlMapper实例
        XmlMapper xmlMapper = new XmlMapper();

        //获取想定文件
        File directory = new File(unzipUrl);
        // 检查目录是否存在
        if (directory.exists() && directory.isDirectory()) {
            // 获取目录下的所有文件和目录
            File[] files = directory.listFiles();

            // 检查files数组是否不为空
            List<ExportSimulation> exportSimulations = null;

            if (files != null) {
                for (File file : files) {
                    // 检查是否为文件
                    if (file.isFile()) {
                        String name = file.getName();
                        System.out.println(name);
                        StringBuilder jsonContent = new StringBuilder();
                        Reader reader = new InputStreamReader(new FileInputStream(file), StandardCharsets.UTF_8);
                        int i;
                        while ((i = reader.read()) != -1) {
                            jsonContent.append((char) i);
                        }
                        //获取后缀名
                        String suffix = name.substring(name.lastIndexOf(".") + 1);
                        System.out.println(suffix);
                        switch (suffix) {
                            case "json":
                                //获取文件中的内容
                                exportSimulations = mappers.readValue(jsonContent.toString(), new TypeReference<List<ExportSimulation>>() {
                                });
                                break;
                            case "xml":
                                // 读取XML文件并转换为Java对象列表
                                ExportSimulationList simulationList = xmlMapper.readValue(file, ExportSimulationList.class);
                                exportSimulations = simulationList.getSimulations();
                                break;
                            case "txt":
                                //获取文件中的内容
                                exportSimulations = mappers.readValue(jsonContent.toString(), new TypeReference<List<ExportSimulation>>() {
                                });
                                break;
                            default:
                                return ResponseResult.warn("解压后的文件没有找到想定文件，请检查！");
                        }
                        for (ExportSimulation exportSimulation : exportSimulations) {
                            //获取Agent
                            System.out.println("导入Agent");
                            Set<Agent> agents = exportSimulation.getAgents();
                            if (agents == null || agents.isEmpty()) {
                                return ResponseResult.warn("Agent数据为空,想定不合法，不予导入！");
                            }
                            Map<String, String> agentKeyMap = agentService.inputBatchAgent(agents, tenantIds, userId, unzipUrl);


                            //获取实例
                            System.out.println("导入实例");
                            Set<AgentInstance> agentInstances = exportSimulation.getAgentInstances();
                            if (agentInstances == null || agentInstances.isEmpty()) {
                                return ResponseResult.warn("实例数据为空,想定不合法，不予导入！");
                            }
                            Map<String, String> agentIdMap = agentInstanceService.inputBatchAgentInstance(agentInstances, agentKeyMap, userId);

                            //获取运行样式
                            System.out.println("导入运行样式");
                            Set<AgentRunningPattern> agentRunningPatterns = exportSimulation.getAgentRunningPatterns();
                            if (agentRunningPatterns == null || agentRunningPatterns.isEmpty()) {
                                return ResponseResult.warn("运行样式数据为空,想定不合法，不予导入！");
                            }
                            Map<String, String> patternSigMap = agentRunningPatternService.inputBatchAgentRunningPattern(agentRunningPatterns, agentIdMap);


                            // 保存想定
                            Simulation simulation = exportSimulation.getSimulation();
                            Simulation originalSimulation = null;
                            try {
                                ObjectMapper mapper = new ObjectMapper();
                                String json = mapper.writeValueAsString(simulation);
                                originalSimulation = mapper.readValue(json, Simulation.class);
                            } catch (Exception e) {
                                throw new RuntimeException("创建AgentInstance深拷贝失败", e);
                            }

                            simulation.setSimulationSig("sostep_" + SnowflakeIdGenerator.getInstance().nextId().toString());
                            Audit audit = simulation.getAudit();
                            audit = AuditUtil.setCreateAudit(loginUser, audit);
                            simulation.setAudit(audit);
                            simulation.setSimulationTag(null);

                            //修改想定下运行样式中的引用
                            List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

                            for (RunningPattern runningPattern : runningPatterns) {
                                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                                    String newAgentId = agentIdMap.get(patternAgentUpdate.getPatternAgentInstId());
                                    patternAgentUpdate.setPatternAgentInstId(newAgentId);
                                }
                                String newPatternSig = patternSigMap.get(runningPattern.getPatternSigRef());
                                runningPattern.setPatternSigRef(newPatternSig);
                            }
                            runningPatterns = runningPatterns.stream()
                                    .filter(runningPattern -> runningPattern.getPatternSigRef() != null && !runningPattern.getPatternSigRef().isEmpty())
                                    .collect(Collectors.toList());

                            simulation.setRunningPatterns(runningPatterns);
                            simulation = saveSimulationWithName(simulation);
                            saveTenantSimulation(tenantIds, simulation);

                            fieldChange.saveFieldChange(originalSimulation, simulation);

                            doeConfigService.saveOneDoe(simulation.getSimulationSig());
                        }
                    }
                }
            } else {
                return ResponseResult.warn("上传的文件解压后未找到任何内容！");
            }

        } else {
            return ResponseResult.warn("指定的路径不是有效的目录");
        }

        return ResponseResult.success("导入成功");

    }

    /**
     * 想定发布
     *
     * @param smiSig
     * @param userId
     * @return
     */
    @Override
    public Simulation publishSim(String smiSig, String userId) {
        LoginUser loginUser = getCurrentUser(userId);
        Simulation simulation = getSimulationById(smiSig);
        List<String> tenantIds = loginUser.getTenantId();

        for (String tenantId : tenantIds) {
            TenantSimulation sim = new TenantSimulation(tenantId, simulation.getSimulationSig(), simulation.getSimulationName());
            //根据租户和想定查询信息
            TenantSimulation tenantSimulation = tenantSimulationService.getRelationByTenantAndSim(sim);
            if (tenantSimulation == null) {
                tenantSimulationService.saveTenantSimulation(sim);
            }
        }

        simulation.setBindTenants(tenantIds);
        mongoTemplate.save(simulation);

        doeConfigService.publishDoe(simulation);

        return simulation;
    }

    /**
     * 合并想定
     *
     * @param mergeSimulationDto
     * @return
     */
    @Override
    public Simulation mergeSimulation(MergeSimulationDto mergeSimulationDto, String userId) {
        //获取想定ID列表
        List<String> simulationIdList = mergeSimulationDto.getSimulationIdList();

        List<RunningPattern> runningPatterns = new ArrayList<>();

        for (String simulationId : simulationIdList) {
            Simulation simulation = getSimulationById(simulationId);
            runningPatterns.addAll(simulation.getRunningPatterns());
        }

        AgentRunningPattern newAgentPattern = new AgentRunningPattern();

        List<PatternAgent> newPatternAgents = new ArrayList<>();
        for (RunningPattern runningPattern : runningPatterns) {
            String patternSig = runningPattern.getPatternSigRef();
            AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSig);
            List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
            newPatternAgents.addAll(patternAgents);
        }


        Map<String, PatternAgent> patternAgentMaps = newPatternAgents.stream()
                .collect(Collectors.toMap(PatternAgent::getAgentId, patternAgent -> patternAgent, (existing, replacement) -> existing));

        List<PatternAgent> uniquePatternAgents = patternAgentMaps.values().stream().collect(Collectors.toList());

        newAgentPattern.setPatternAgents(uniquePatternAgents);

        newAgentPattern = agentRunningPatternService.updateAgentPattern(newAgentPattern);

        RunningPattern runPattern = new RunningPattern();
        runPattern.setPatternSigRef(newAgentPattern.getPatternSig());

        List<PatternAgentUpdate> newPatternAgentUpdates = new ArrayList();

        for (PatternAgent patternAgent : uniquePatternAgents) {
            PatternAgentUpdate update = new PatternAgentUpdate();
            update.setPatternAgentInstId(patternAgent.getAgentId());
            update.setPatternAgentAzimuth(patternAgent.getAzimuth());
            newPatternAgentUpdates.add(update);
        }

        List<RunningPattern> newRunningPatterns = new ArrayList<>();
        runPattern.setPatternAgentUpdates(newPatternAgentUpdates);
        newRunningPatterns.add(runPattern);

        Simulation newSimulation = new Simulation();
        newSimulation.setRunningPatterns(newRunningPatterns);
        newSimulation.setSimulationName(mergeSimulationDto.getSimulationName());
        newSimulation = saveSimulation(newSimulation);
        //获取用户绑定的租户
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();

        Audit audit = newSimulation.getAudit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        newSimulation.setAudit(audit);

        saveTenantSimulation(tenantIds, newSimulation);
        return newSimulation;
    }

    /**
     * 拆分想定
     *
     * @param mergeSimulationDto
     * @param userId
     * @return
     */
    @Override
    public List<Simulation> splitSimulation(List<MergeSimulationDto> mergeSimulationDto, String userId) {
        //获取用户绑定的租户
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();
        List<Simulation> simulationList = new ArrayList<>();
        for (MergeSimulationDto dto : mergeSimulationDto) {
            Simulation newSimulation = new Simulation();
            Audit audit = newSimulation.getAudit();
            audit = AuditUtil.setCreateAudit(loginUser, audit);
            newSimulation.setAudit(audit);
            List<String> simulationIdList = dto.getSimulationIdList();
            List<String> patternSigList = dto.getPatternSigList();
            for (String simulationId : simulationIdList) {
                Simulation simulation = getSimulationById(simulationId);
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
                List<RunningPattern> newRunningPatterns = new ArrayList<RunningPattern>();
                for (RunningPattern runningPattern : runningPatterns) {
                    if (patternSigList.contains(runningPattern.getPatternSigRef())) {
                        newRunningPatterns.add(runningPattern);
                    }
                }
                newSimulation.setRunningPatterns(newRunningPatterns);
            }
            newSimulation.setSimulationName(dto.getSimulationName());
            saveTenantSimulation(tenantIds, newSimulation);
            Simulation simulation = saveSimulation(newSimulation);
            simulationList.add(simulation);
        }
        return simulationList;
    }


    /**
     * 从想定中获取编队信息
     *
     * @param simulation
     * @return
     */
    @Override
    public Simulation getFormations(Simulation simulation, String userId) {
        List<Formation> formations = simulation.getFormations();
        if (formations == null) {
            return simulation;
        }
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        List<Formation> formationSim = new ArrayList<Formation>();

        Set<String> AllAgentId = new HashSet<>();

        Set<String> repeatedId = new HashSet<>();


        if (formations != null && !formations.isEmpty()) {
            Iterator<Formation> iterator = formations.iterator();
            while (iterator.hasNext()) {
                Formation formation = iterator.next();
                String formationSig = formation.getFormationSig();
                formation = formationService.getFormationById(formationSig);
                List<FormationMember> formationMembers = formation.getFormationMembers();
                for (FormationMember member : formationMembers) {
                    String agentId = member.getAgentId();
                    boolean flag = AllAgentId.add(agentId);
                    if (!flag) {
                        repeatedId.add(agentId);
                    }
                }
                formationSim.add(formation);
            }
        }


        //从所有运行样式中去掉重复数据
        for (RunningPattern rp : runningPatterns) {
            List<PatternAgentUpdate> patternAgentUpdates = rp.getPatternAgentUpdates();
            List<PatternAgentUpdate> filteredUpdates = new ArrayList<>();
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                if (!repeatedId.contains(patternAgentUpdate.getPatternAgentInstId())) {
                    filteredUpdates.add(patternAgentUpdate);
                }
            }
            rp.setPatternAgentUpdates(filteredUpdates);
        }


        for (RunningPattern rp : runningPatterns) {
            List<PatternAgentUpdate> patternAgentUpdates = rp.getPatternAgentUpdates();
            List<PatternAgentUpdate> patternAgentUpdateCopy = new ArrayList<>(rp.getPatternAgentUpdates());
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdateCopy) {
                if (repeatedId.contains(patternAgentUpdate.getPatternAgentInstId())) {
                    patternAgentUpdateCopy.remove(patternAgentUpdate);
                }
            }
            rp.setPatternAgentUpdates(patternAgentUpdateCopy);
        }

        simulation.setRunningPatterns(runningPatterns);
        simulation.setFormations(formationSim);


        //获取用户绑定的租户
        LoginUser loginUser = getCurrentUser(userId);
        //设置想定创建人信息
        Audit audit = simulation.getAudit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        simulation.setAudit(audit);

        List<String> tenantIds = loginUser.getTenantId();

        saveTenantSimulation(tenantIds, simulation);

        simulation = saveSimulation(simulation);
        return simulation;
    }


    @Override
    public Simulation deleteInstInSimulation(String key, String instKey) {
        //根据id查询体系仿真对象
        Simulation simulation = getSimulationById(key);

        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        //获取所有的子级实例
        List<AgentInstance> agentInstByParentId = agentInstanceService.getAgentInstByParentId(instKey);
        List<String> agentIds = new ArrayList<String>();
        agentIds.add(instKey);
        if (!agentInstByParentId.isEmpty()) {
            agentIds.addAll(agentInstByParentId.stream()
                    .map(AgentInstance::getAgentId)
                    .collect(Collectors.toList()));
        }


        // 首先，创建一个集合来存储需要保留的RunningPattern对象
        List<RunningPattern> newRunPattern = new ArrayList<>();

        for (RunningPattern runningPattern : runningPatterns) {
            String patternSigRef = runningPattern.getPatternSigRef();
            System.out.println("运行样式ID " + patternSigRef);
            if (patternSigRef == null) {
                continue;
            }
            AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSigRef);
            if (agentPattern == null) {
                continue;
            }

            //判断运行样式是否被用到，如果没有被使用则进行删除
            Query query = new Query(Criteria.where("runningPatterns.patternSigRef").is(patternSigRef));
            List<Simulation> simulations = mongoTemplate.find(query, Simulation.class);
            if (simulations.isEmpty()) {
                //删除运行样式
                agentRunningPatternService.deleteAgentPattern(patternSigRef);
            }

            List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

            // 使用迭代器删除想定中符合条件的实例
            patternAgents.removeIf(patternAgent ->
                    agentIds.contains(patternAgent.getAgentId()));

            if (patternAgents == null || patternAgents.isEmpty()) {
                //删除运行样式
                agentRunningPatternService.deleteAgentPattern(patternSigRef);
            } else {
                agentRunningPatternService.updateAgentPattern(agentPattern);
            }


            List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
            // 使用迭代器删除想定中符合条件的实例
            patternAgentUpdates.removeIf(patternAgentUpdate ->
                    agentIds.contains(patternAgentUpdate.getPatternAgentInstId())
            );

            // 如果patternAgentUpdates不为空，则添加到toRetain列表
            if (!patternAgentUpdates.isEmpty()) {
                newRunPattern.add(runningPattern);
            }
        }

        // 更新runningPatterns为保留下来的列表
        runningPatterns.clear();
        runningPatterns.addAll(newRunPattern);

        // 更新simulation对象的runningPatterns
        simulation.setRunningPatterns(runningPatterns);

        //删除 编队中的实例
        List<Formation> formations = simulation.getFormations();
        List<Formation> updatedFormations = new ArrayList<>();
        for (Formation formation : formations) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            // 使用迭代器来安全地移除元素
            Iterator<FormationMember> iterator = formationMembers.iterator();
            while (iterator.hasNext()) {
                FormationMember formationMember = iterator.next();
                if (instKey.equals(formationMember.getAgentId())) {
                    iterator.remove(); // 使用迭代器的remove方法安全移除元素
                }
            }
            // 将更新后的Formation对象添加到新列表中
            updatedFormations.add(formation);
        }

        simulation.setFormations(updatedFormations);
        simulation = saveSimulation(simulation);

        return simulation;
    }


    /**
     * 获取想定下与编队中的重复实例
     *
     * @param simulationId
     * @return
     */
    @Override
    public List<AgentInstance> getUnrepeatedAgentInst(String simulationId) {

        //查询想定下是否有该实例
        Simulation simulation = mongoTemplate.findById(simulationId, Simulation.class);
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        List<String> agentIds = runningPatterns.stream()
                .flatMap(runningPattern -> runningPattern.getPatternAgentUpdates().stream()) // 将每个 RunningPattern 的 patternAgentUpdates 扁平化为一个 Stream
                .map(PatternAgentUpdate::getPatternAgentInstId) // 获取每个 PatternAgentUpdate 的 patternAgentInstId
                .collect(Collectors.toList());
        List<Formation> formations = simulation.getFormations();

        for (Formation formation : formations) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            List<FormationMember> repeatedAgentInst = new ArrayList<>();

            for (FormationMember formationMember : formationMembers) {
                //获取实例Id
                String agentId = formationMember.getAgentId();
                if (agentIds.contains(agentId)) {
                    agentIds.remove(agentId);
                }
            }
        }

        List<AgentInstance> agents = new ArrayList<>();
        for (String agentId : agentIds) {
            AgentInstance agentInstById = agentInstanceService.getAgentInstById(agentId);
            agents.add(agentInstById);
        }

        return agents;
    }

    @Override
    public void tempGetAllSim(String tenantId) {
        List<Simulation> all = mongoTemplate.findAll(Simulation.class);
        for (Simulation agent : all) {
            TenantSimulation tenantAgent = new TenantSimulation();
            tenantAgent.setSimulationId(agent.getSimulationSig());
            tenantAgent.setTenantId(tenantId);
            tenantAgent.setSimulationName(agent.getSimulationName());
            tenantSimulationService.saveTenantSimulation(tenantAgent);
        }
    }


    /**
     * 根据想定列表查询实例树
     *
     * @param key
     * @param campSig
     * @return
     */
    @Override
    public ResponseResult getInstanceBySid(String key, String campSig) {
        List<AgentInstanceDto> agentInstanceDtos = new ArrayList<>();

        Camp camp = mongoTemplate.findById(campSig, Camp.class);
        if (camp == null) {
            return ResponseResult.warn("参与方不存在");
        }

        Boolean isLeader = camp.getIsLeader();
        //根据id查询体系仿真对象
        Simulation simulation = getSimulationById(key);
        //获取运行时添加的实例
        AgentRunningPattern agentRunningPattern = CommonUtil.tempRunPattern.get(key);

        try {
            if (simulation != null) {
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
                if (agentRunningPattern != null) {
                    RunningPattern tempRunPattern = new RunningPattern();
                    tempRunPattern.setPatternSigRef(agentRunningPattern.getPatternSig());
                    runningPatterns.add(tempRunPattern);
                }

                if (runningPatterns == null) {
                    return null;
                }

                //获取运行样式下的实例
                for (RunningPattern runningPattern : runningPatterns) {
                    String patternSigRef = runningPattern.getPatternSigRef();
                    if (patternSigRef == null) {
                        continue;
                    }
                    AgentRunningPattern agentPattern = null;
                    if (agentRunningPattern == null || patternSigRef != agentRunningPattern.getPatternSig()) {
                        agentPattern = agentRunningPatternService.getAgentPattern(patternSigRef);
                    } else {
                        agentPattern = agentRunningPattern;
                    }
                    if (agentPattern == null) {
                        continue;
                    }
                    List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

                    for (PatternAgent patternAgent : patternAgents) {
                        String agentId = patternAgent.getAgentId();
                        AgentInstance agentInst = agentInstanceService.getAgentInstById(agentId);
                        if (agentInst != null) {
                        }
                        if (agentInst != null && isLeader || (agentInst.getIffcode() != null && agentInst.getIffcode().equals(camp.getIffCode()))) {
                            AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
                            BeanUtils.copyProperties(agentInst, agentInstanceDto);
                            agentInstanceDto.setWaypoints(patternAgent.getWaypoints());
                            agentInstanceDtos.add(agentInstanceDto);
                        }
                    }

                    for (PatternAgent patternAgent : patternAgents) {
                        String agentId = patternAgent.getAgentId();
                        String parentPath = patternAgent.getAsmParentPath();
                        String[] paths = parentPath.split("/");
                        List<String> pathList = Arrays.asList(paths);

                        Optional<AgentInstanceDto> agentInstanceDtoOptional = agentInstanceDtos.stream()
                                .filter(instDto -> instDto.getAgentId().equals(agentId))
                                .findFirst();

                        if (agentInstanceDtoOptional.isPresent()) {
                            AgentInstanceDto agentInstanceDto = agentInstanceDtoOptional.get();
                            int index = agentInstanceDtos.indexOf(agentInstanceDto);

                            int pathIndex = pathList.indexOf(agentId);

                            if (pathIndex > 0) {
                                String parentAgentId = pathList.get(pathIndex - 1);
                                Optional<AgentInstanceDto> parentAgentInstanceDtoOptional = agentInstanceDtos.stream()
                                        .filter(instDto -> instDto.getAgentId().equals(parentAgentId))
                                        .findFirst();

                                if (parentAgentInstanceDtoOptional.isPresent()) {
                                    AgentInstanceDto parentAgentInstanceDto = parentAgentInstanceDtoOptional.get();
                                    int parentIndex = agentInstanceDtos.indexOf(parentAgentInstanceDto);

                                    List<AgentInstanceDto> subAgentInstances = parentAgentInstanceDto.getSubAgentInstances();
                                    if (subAgentInstances == null) {
                                        subAgentInstances = new ArrayList<>();
                                    }
                                    subAgentInstances.add(agentInstanceDto);
                                    parentAgentInstanceDto.setSubAgentInstances(subAgentInstances);
                                    agentInstanceDtos.set(parentIndex, parentAgentInstanceDto);
                                    agentInstanceDtos.remove(index);
                                }
                            }
                        }
                    }
                }
            }
        } catch (
                Exception e) {
            e.printStackTrace();
        }
        return ResponseResult.success(agentInstanceDtos);
    }

    /**
     * 根据租户Id查询想定信息
     *
     * @param tenantIds
     * @return
     */
    @Override
    public List<TenantSimulation> getTenantAgentByTenantId(List<String> tenantIds) {
        List<TenantSimulation> relationByTenant = tenantSimulationService.getRelationByTenant(tenantIds);
        return relationByTenant;
    }


    /**
     * 删除想定下的编队
     *
     * @param key
     * @param formationId
     * @return
     */
    @Override
    public Simulation deleteFormationInSim(String key, String formationId) {
        Simulation simulation = mongoTemplate.findById(key, Simulation.class);
        List<Formation> formations = simulation.getFormations();
        Iterator<Formation> iterator = formations.iterator();
        while (iterator.hasNext()) {
            Formation formation = iterator.next();
            if (formation.getFormationSig().equals(formationId)) {
                iterator.remove();
                break;
            }
        }

        simulation.setFormations(formations);
        simulation = mongoTemplate.save(simulation);
        return simulation;
    }


    /**
     * 从想定下某个编队中移除指定实例
     *
     * @param key
     * @param formationId
     * @param instKey
     * @return
     */
    @Override
    public Simulation deleteInstFromFormation(String key, String formationId, String instKey) {
        Simulation simulation = mongoTemplate.findById(key, Simulation.class);
        List<Formation> formations = simulation.getFormations();
        List<Formation> updatedFormations = new ArrayList<>();
        for (Formation formation : formations) {
            List<FormationMember> formationMembers = formation.getFormationMembers();
            // 使用迭代器来安全地移除元素
            Iterator<FormationMember> iterator = formationMembers.iterator();
            while (iterator.hasNext()) {
                FormationMember formationMember = iterator.next();
                if (instKey.equals(formationMember.getAgentId())) {
                    iterator.remove(); // 使用迭代器的remove方法安全移除元素
                }
            }
            // 将更新后的Formation对象添加到新列表中
            updatedFormations.add(formation);
        }
        simulation.setFormations(updatedFormations);
        simulation = mongoTemplate.save(simulation);
        return simulation;
    }

    /**
     * 向想定下某个编队中添加实例
     *
     * @param memberDto
     * @return
     */
    @Override
    public Simulation saveAgentInstToFormation(FormationMemberDto memberDto) {
        Simulation simulation = mongoTemplate.findById(memberDto.getScenarioId(), Simulation.class);
        if (simulation == null) {
            return null;
        }
        List<Formation> formations = simulation.getFormations();
        formations.stream()
                .filter(formation -> formation.getFormationSig().equals(memberDto.getFormationSig()))
                .findFirst() // 查找第一个匹配的Formation
                .ifPresent(formation -> { // 如果找到了匹配的Formation
                    List<FormationMember> formationMembers = formation.getFormationMembers();
                    if (formationMembers == null) {
                        formationMembers = new ArrayList<>();
                        formation.setFormationMembers(formationMembers);
                    }
                    FormationMember member = new FormationMember();
                    BeanUtils.copyProperties(memberDto, member);
                    formationMembers.add(member);
                });

        simulation.setFormations(formations);
        simulation = mongoTemplate.save(simulation);
        return simulation;
    }


    /**
     * 获取打开的想定下的实例树
     *
     * @return
     */
    @Override
    public List<AgentInstanceDto> getOpenSimInstance() {
        Query query = new Query(Criteria.where("simulationOpStatus").is(1));
        Simulation simulation = mongoTemplate.findOne(query, Simulation.class);

        List<AgentInstanceDto> agentInstanceDtos = new ArrayList<>();

        //构建返回的列表
        try {
            if (simulation != null) {
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

                if (runningPatterns == null) {
                    return null;
                }

                //获取运行样式下的实例
                for (RunningPattern runningPattern : runningPatterns) {
                    String patternSigRef = runningPattern.getPatternSigRef();
                    if (patternSigRef == null) {
                        continue;
                    }
                    AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSigRef);
                    if (agentPattern == null) {
                        continue;
                    }
                    List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

                    for (PatternAgent patternAgent : patternAgents) {
                        String agentId = patternAgent.getAgentId();
                        AgentInstance agentInst = agentInstanceService.getAgentInstById(agentId);
                        AgentInstanceDto agentInstanceDto = new AgentInstanceDto();
                        BeanUtils.copyProperties(agentInst, agentInstanceDto);
                        agentInstanceDtos.add(agentInstanceDto);
                    }

                    for (PatternAgent patternAgent : patternAgents) {
                        String agentId = patternAgent.getAgentId();
                        String parentPath = patternAgent.getAsmParentPath();
                        String[] paths = parentPath.split("/");
                        List<String> pathList = Arrays.asList(paths);

                        Optional<AgentInstanceDto> agentInstanceDtoOptional = agentInstanceDtos.stream()
                                .filter(instDto -> instDto.getAgentId().equals(agentId))
                                .findFirst();

                        if (agentInstanceDtoOptional.isPresent()) {
                            AgentInstanceDto agentInstanceDto = agentInstanceDtoOptional.get();
                            int index = agentInstanceDtos.indexOf(agentInstanceDto);

                            int pathIndex = pathList.indexOf(agentId);

                            if (pathIndex > 0) {
                                String parentAgentId = pathList.get(pathIndex - 1);
                                Optional<AgentInstanceDto> parentAgentInstanceDtoOptional = agentInstanceDtos.stream()
                                        .filter(instDto -> instDto.getAgentId().equals(parentAgentId))
                                        .findFirst();

                                if (parentAgentInstanceDtoOptional.isPresent()) {
                                    AgentInstanceDto parentAgentInstanceDto = parentAgentInstanceDtoOptional.get();
                                    int parentIndex = agentInstanceDtos.indexOf(parentAgentInstanceDto);

                                    List<AgentInstanceDto> subAgentInstances = parentAgentInstanceDto.getSubAgentInstances();
                                    if (subAgentInstances == null) {
                                        subAgentInstances = new ArrayList<>();
                                    }
                                    subAgentInstances.add(agentInstanceDto);
                                    parentAgentInstanceDto.setSubAgentInstances(subAgentInstances);
                                    agentInstanceDtos.set(parentIndex, parentAgentInstanceDto);
                                    agentInstanceDtos.remove(index);
                                }
                            }
                        }
                    }
                }
            }
        } catch (
                Exception e) {
            e.printStackTrace();
        }
        return agentInstanceDtos;
    }

    /**
     * 获取当前打开的想定
     *
     * @return
     */
    @Override
    public Simulation getSelectedSysOfSys(String userId) {
        Query query = new Query(Criteria.where("selectedUser").in(userId).and("selected").is(true));
        Simulation simulation = mongoTemplate.findOne(query, Simulation.class);
        return simulation;
    }

    @Override
    public Map<String, Agent> getDebugInstanceBySId(String key) {
        Map<String, Agent> debugData = new HashMap<String, Agent>();

        //根据id查询体系仿真对象
        Simulation simulation = getSimulationById(key);

        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

        //获取运行样式下的实例
        for (RunningPattern runningPattern : runningPatterns) {
            String patternSigRef = runningPattern.getPatternSigRef();
            if (patternSigRef == null) {
                continue;
            }
            AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSigRef);

            List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

            for (PatternAgent patternAgent : patternAgents) {
                String agentId = patternAgent.getAgentId();
                Agent agent = agentService.getAgent(patternAgent.getAgentKey());
                debugData.put(agentId, agent);
            }
        }

        //获取运行时添加的实例
        AgentRunningPattern agentRunningPattern = CommonUtil.tempRunPattern.get(key);
        if (agentRunningPattern != null) {
            List<PatternAgent> patternAgents = agentRunningPattern.getPatternAgents();

            for (PatternAgent patternAgent : patternAgents) {
                String agentId = patternAgent.getAgentId();
                Agent agent = agentService.getAgent(patternAgent.getAgentKey());
                debugData.put(agentId, agent);
            }
        }

        return debugData;
    }


    /**
     * 修改当前用户选中的想定
     *
     * @param smiSig
     * @param userId
     */
    @Override
    public void selectSim(String smiSig, String userId) {
        Query query = new Query(Criteria.where("selectedUser").in(userId).and("selected").is(true));
        Simulation simulation = mongoTemplate.findOne(query, Simulation.class);
        if (simulation != null) {
            List<String> selectedUser = simulation.getSelectedUser();
            if (selectedUser != null) {
                selectedUser.remove(userId);
            }

            simulation.setSelectedUser(selectedUser);
            simulation.setSelected(false);

            mongoTemplate.save(simulation);
        }

        //选中新的想定
        simulation = mongoTemplate.findById(smiSig, Simulation.class);
        if (simulation != null) {
            List<String> selectedUser = simulation.getSelectedUser();
            if (selectedUser == null) {
                selectedUser = new ArrayList<>();
            }
            selectedUser.add(userId);
            simulation.setSelectedUser(selectedUser);
            simulation.setSelected(true);
            mongoTemplate.save(simulation);
        }
    }

    @Override
    public List<Doctrine> getDoctrineBySid(String key) {
        Simulation simulation = getSimulationById(key);

        //先按照一个建制关系返回数据
        List<Doctrine> doctrines = new ArrayList<>();
        if (simulation != null) {
            List<RunningPattern> runningPatterns = simulation.getRunningPatterns();

            //获取运行样式下的实例
            for (RunningPattern runningPattern : runningPatterns) {
                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                List<String> instList = patternAgentUpdates.stream()
                        .map(PatternAgentUpdate::getPatternAgentInstId)
                        .collect(Collectors.toList());


                for (String instId : instList) {
                    AgentInstance instance = agentInstanceService.getAgentInstById(instId);
                    if (instance == null) {
                        continue;
                    }
                    if (instance.getDoctrines() != null) {
                        doctrines.addAll(instance.getDoctrines());
                    }

                }
            }
        }
        return doctrines;

    }

    @Override
    public List<AgentRunningPattern> getRunPatternBySid(String key) {
        Simulation simulation = mongoTemplate.findById(key, Simulation.class);
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<String> runPatternSigs = runningPatterns.stream()
                .map(RunningPattern::getPatternSigRef)
                .collect(Collectors.toList());

        Query query = new Query(Criteria.where("_id").in(runPatternSigs));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query, AgentRunningPattern.class);
        return agentRunningPatterns;
    }


    @Override
    public Simulation copySimulation(String simulationSig, String userId) {
        LoginUser loginUser = getCurrentUser(userId);
        List<String> tenantIds = loginUser.getTenantId();

        Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);


        // 获取原想定的数据
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        if (runningPatterns != null && !runningPatterns.isEmpty()) {
            //获取运行样式下的实例和运行样式
            Set<AgentRunningPattern> agentRunningPatterns = new HashSet<>();
            Set<AgentInstance> agentInstances = new HashSet<>();
            Set<Agent> agents = new HashSet<>();
            if (runningPatterns != null) {
                for (RunningPattern runningPattern : runningPatterns) {
                    if (runningPattern == null || runningPattern.getPatternSigRef() == null) {
                        continue;
                    }
                    AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(runningPattern.getPatternSigRef());
                    agentRunningPatterns.add(agentPattern);

                    List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                    List<String> instList = patternAgentUpdates.stream()
                            .map(PatternAgentUpdate::getPatternAgentInstId)
                            .collect(Collectors.toList());

                    for (String instId : instList) {
                        AgentInstance instance = agentInstanceService.getAgentInstById(instId);
                        if (instance != null) {
                            agentInstances.add(instance);

                            //根据实例查询AgentData
                            Agent agent = agentService.getAgent(instance.getAgentKey());
                            agents.add(agent);
                        }
                    }
                }
            }


            //获取Agent
            System.out.println("新建Agent");
            Map<String, String> agentKeyMap = agentService.inputBatchAgent(agents, tenantIds, userId, null);


            //获取实例
            System.out.println("新建实例");
            Map<String, String> agentIdMap = agentInstanceService.inputBatchAgentInstance(agentInstances, agentKeyMap, userId);

            //获取运行样式
            System.out.println("新建运行样式");
            Map<String, String> patternSigMap = agentRunningPatternService.inputBatchAgentRunningPattern(agentRunningPatterns, agentIdMap);

            //修改想定下运行样式中的引用
            for (RunningPattern runningPattern : runningPatterns) {
                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                    String newAgentId = agentIdMap.get(patternAgentUpdate.getPatternAgentInstId());
                    patternAgentUpdate.setPatternAgentInstId(newAgentId);
                }
                String newPatternSig = patternSigMap.get(runningPattern.getPatternSigRef());
                runningPattern.setPatternSigRef(newPatternSig);
            }
            simulation.setRunningPatterns(runningPatterns);

        }

        // 保存想定
        simulation.setSimulationSig("sostep_" + SnowflakeIdGenerator.getInstance().nextId().toString());
        Audit audit = simulation.getAudit();
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        simulation.setAudit(audit);
        simulation.setSimulationTag(null);
        simulation = saveSimulationWithName(simulation);


        //设置想定在指定租户下可以访问
        saveTenantSimulation(tenantIds, simulation);

        //新建DoE
        System.out.println("新建Doe");
        doeConfigService.saveOneDoe(simulation.getSimulationSig());
        return simulation;
    }

    @Override
    public boolean isAccess(String simulationSig, String userId) {
        Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);
        String createdById = simulation.getAudit().getCreatedById();
        return userId.equals(createdById);
    }


    /**
     * 批量导出想定和Agent
     * @return
     */
    @Override
    public ResponseEntity batchExportSimulationAndAgent() {
        //获取导出路径
        String agentDir = directoryUtil.agentDir;

        DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy.MM.dd.HH.mm.ss", Locale.CHINA);
        String date = LocalDateTime.now().format(formatter);

        String exportUrl = Paths.get(agentDir).resolve(date).toString();


        //导出
        Criteria criteria = Criteria.where("isDelete").is(false);
        criteria.and("audit.createdById").is("229023529002975232");
        Query agentQuery = new Query(criteria);
        List<Agent> agents = mongoTemplate.find(agentQuery, Agent.class);

        List<Agent> agentList = new ArrayList<>();

        //根据想定获取实例和运行样式
        String agentZipName = "Agent合集" + "-" + date;
        Path agentsPath = Paths.get(exportUrl).resolve(agentZipName);

        String allSimulationZipName = "想定合集" + "-" + date;
        Path simulationPath = Paths.get(exportUrl).resolve(allSimulationZipName);

        if (!agentsPath.toFile().exists()) {
            agentsPath.toFile().mkdirs();
        }
        try {
            for (Agent agent : agents) {
                if (agent == null) {
                    continue;
                }
                Model model = agent.getModel();
                if (model != null) {
                    String modelName = model.getModelName();
                    String newModelName = modelName.replace(":", "");
                    Path modelPath = agentsPath.resolve(newModelName);

                    // 修改各种路径
                    List<ModelUrl> urlsToUpdate = Arrays.asList(
                            model.getDimModelUrls(),
                            Collections.singletonList(model.getIcon()),
                            Collections.singletonList(model.getMapIconUrl()),
                            Collections.singletonList(model.getPakUrl()),
                            Collections.singletonList(model.getThumbnail())
                    ).stream().flatMap(Collection::stream).filter(Objects::nonNull).collect(Collectors.toList());


                    urlsToUpdate.forEach(url -> {
                        Optional.ofNullable(url).ifPresent(u -> {
                            try {
                                if (u.getUrl() != null) {
                                    downloadAndPak.Download(
                                            modelPath.toString(),
                                            u.getOssSig(),
                                            assetUrlResolver.resolveUrl(u.getUrl())
                                    );
                                    u.setUrl(modelName + "/" + u.getOssSig());
                                } else {
                                    u.setUrl(null);
                                }

                            } catch (IOException e) {
                                e.printStackTrace();
                            }
                        });
                    });
                }
                agentList.add(agent);
            }

            exportUtil.convertAgentListToFile(agentsPath.toString(), agentList, "agent");

            downloadAndPak.zipFile(agentsPath.toString());



            if (!simulationPath.toFile().exists()) {
                simulationPath.toFile().mkdirs();
            }

            Criteria criteria2 = Criteria.where("audit.createdById").is("229023529002975232");
            Query simulationQuery = new Query(criteria2);
            List<Simulation> simulations = mongoTemplate.find(simulationQuery, Simulation.class);

            for (Simulation simulation : simulations) {
                List<ExportSimulation> exportSimulationList = new ArrayList<>();

                //根据想定获取实例和运行样式
                VersionData version = versionUtil.getVersion();
                String simulationZipName = simulation.getSimulationName() + "-" + version.getVersionNo() + "-" + simulation.getVersion() + "-" + date;
                ExportSimulation exportSimulation = getAgentInstAndPattern(simulation, simulationPath.toString(), simulationZipName);
                exportSimulationList.add(exportSimulation);
                exportUtil.convertSimulationListToFile(simulationPath.toString(), exportSimulationList, simulationZipName, "json");
                //打包文件
                Path resolve = simulationPath.resolve(simulationZipName);
                exportUtil.zipFile(simulationPath.toString(), simulationZipName);

                File simulationFile1 = new File(resolve.toString());
                exportUtil.deleteFolder(simulationFile1);
            }
            downloadAndPak.zipFile(simulationPath.toString());

            File agentFile1 = new File(agentsPath.toString());
            exportUtil.deleteFolder(agentFile1);
            File simulationFile1 = new File(simulationPath.toString());
            exportUtil.deleteFolder(simulationFile1);

            downloadAndPak.zipFile(exportUrl);

            return downloadAndPak.exportZip(exportUrl.toString(), date);
        } catch (IOException e) {
            throw new RuntimeException(e);
        } finally {
            File file1 = new File(exportUrl);
            exportUtil.deleteFolder(file1);
            File file2 = new File(exportUrl + ".zip");
            file2.delete();
        }
    }


    /**
     * 保存想定和租户的关系
     *
     * @param tenantIds
     * @param simulation
     */
    private void saveTenantSimulation(List<String> tenantIds, Simulation simulation) {
        for (String tenantId : tenantIds) {
            TenantSimulation tenantSimulation = new TenantSimulation();
            tenantSimulation.setTenantId(tenantId);
            tenantSimulation.setSimulationId(simulation.getSimulationSig());
            tenantSimulation.setSimulationName(simulation.getSimulationName());
            tenantSimulationService.saveTenantSimulation(tenantSimulation);
        }
    }


//    /**
//     * 想定导入
//     *
//     * @return
//     */
//    @Override
//    @LogMethodOperation(action = ModuleAction.IMPORT,module = Module.SIMULATION)
//    public ResponseResult inputSimulation(String unzipUrl, String userId) {
//        System.out.println("测试切面方法被调用");
//        // 创建原始租户对象
//        Tenant originalTenant = new Tenant();
//        originalTenant.setTenantId("000001");
//        originalTenant.setTenantName("原始租户");
//        originalTenant.setSystemName("原始系统");
//        originalTenant.setDoeMaxRunNum(100);
//        originalTenant.setEnable(true);
//        originalTenant.setIconStatus(false);
//        originalTenant.setCampStatus(false);
//        originalTenant.setBuiltIn(false);
//
//        // 创建修改后的租户对象
//        Tenant modifiedTenant = new Tenant();
//        modifiedTenant.setTenantId("000001");
//        modifiedTenant.setTenantName("修改后的租户");
//        modifiedTenant.setSystemName("新系统");
//        modifiedTenant.setDoeMaxRunNum(200);
//        modifiedTenant.setEnable(false);
//        modifiedTenant.setIconStatus(true);
//        modifiedTenant.setCampStatus(true);
//        modifiedTenant.setBuiltIn(true);
//
//
//        objectDiffUtil.saveFieldChange(originalTenant, modifiedTenant);
//
//        return ResponseResult.success("导入成功");
//    }



    @Override
    public ResponseResult saveSimulationBuild(String  simulationSig,String buildSig, String userId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return ResponseResult.error("想定不存在");
        }

        BuildAgent build = mongoTemplate.findById(buildSig, BuildAgent.class);

        if (build == null) {
            return ResponseResult.error("建筑对象为空");
        }
        List<BuildAgent> buildings = simulation.getBuildings();
        if (buildings == null) {
            buildings = new ArrayList<>();
        }
        if (build.getBuildAgentKey() == null || build.getBuildAgentKey().isEmpty()) {
            build.setBuildAgentKey(SnowflakeIdGenerator.getInstance().nextId());
        }
        buildings.add(build);
        simulation.setBuildings(buildings);
        simulation = saveSimulation(simulation);
        return ResponseResult.success(simulation.getBuildings());
    }

    @Override
    public ResponseResult updateSimulationBuild(String simulationSig, BuildAgent build, String userId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return ResponseResult.error("想定不存在");
        }
       
        if (build == null) {
            return ResponseResult.error("建筑对象为空");
        }
        if (build.getBuildAgentKey() == null || build.getBuildAgentKey().isEmpty()) {
            return ResponseResult.error("建筑id不能为空");
        }
        List<BuildAgent> buildings = simulation.getBuildings();
        if (buildings == null || buildings.isEmpty()) {
            return ResponseResult.error("想定下无建筑数据");
        }
        boolean updated = false;
        for (int i = 0; i < buildings.size(); i++) {
            BuildAgent target = buildings.get(i);
            if (build.getBuildAgentKey().equals(target.getBuildAgentKey())) {
                buildings.set(i, build);
                updated = true;
                break;
            }
        }
        if (!updated) {
            return ResponseResult.error("想定下无该建筑");
        }
        simulation.setBuildings(buildings);
        simulation = saveSimulation(simulation);
        return ResponseResult.success(simulation.getBuildings());
    }



    @Override
    public ResponseResult deleteSimulationBuild(String simulationSig, String buildId, String userId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return ResponseResult.error("想定不存在");
        }
       
        List<BuildAgent> buildings = simulation.getBuildings();
        if (buildings == null || buildings.isEmpty()) {
            return ResponseResult.error("想定下无建筑数据");
        }
        boolean removed = buildings.removeIf(item -> buildId.equals(item.getBuildAgentKey()));
        if (!removed) {
            return ResponseResult.error("想定下无该建筑");
        }
        simulation.setBuildings(buildings);
        simulation = saveSimulation(simulation);
        return ResponseResult.success(simulation.getBuildings());
    }

    @Override
    public ResponseResult getSimulationBuildById(String simulationSig, String buildId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return ResponseResult.error("想定不存在");
        }
        List<BuildAgent> buildings = simulation.getBuildings();

        return ResponseResult.success(buildings);
    }

    @Override
    public ResponseResult getAllSimulationBuild(String simulationSig) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) {
            return ResponseResult.error("想定不存在");
        }
        return ResponseResult.success(simulation.getBuildings());
    }

    @Override
    public ResponseResult saveSimulationElevationAsset(String simulationSig, String elevationSig, String userId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) return ResponseResult.error("想定不存在");
        if (!isAccess(simulationSig, userId)) return ResponseResult.none("您没有操作当前想定的权限");

        ElevationAsset asset = mongoTemplate.findById(elevationSig, ElevationAsset.class);
        if (asset == null) return ResponseResult.error("高程资产不存在");

        List<ElevationAsset> assets = simulation.getElevationAssets();
        if (assets == null) assets = new ArrayList<>();
        boolean exists = assets.stream().anyMatch(item -> item != null
                && elevationSig.equals(item.getElevationSig()));
        if (exists) return ResponseResult.warn("当前想定已添加该高程资产");

        assets.add(asset);
        simulation.setElevationAssets(assets);
        simulation = saveSimulation(simulation);
        return ResponseResult.success(simulation.getElevationAssets());
    }

    @Override
    public ResponseResult deleteSimulationElevationAsset(String simulationSig, String elevationSig, String userId) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) return ResponseResult.error("想定不存在");
        if (!isAccess(simulationSig, userId)) return ResponseResult.none("您没有操作当前想定的权限");

        List<ElevationAsset> assets = simulation.getElevationAssets();
        if (assets == null || assets.isEmpty()) return ResponseResult.error("当前想定没有高程资产");
        boolean removed = assets.removeIf(item -> item != null
                && elevationSig.equals(item.getElevationSig()));
        if (!removed) return ResponseResult.error("当前想定中未找到该高程资产");

        simulation.setElevationAssets(assets);
        simulation = saveSimulation(simulation);
        return ResponseResult.success(simulation.getElevationAssets());
    }

    @Override
    public ResponseResult getAllSimulationElevationAsset(String simulationSig) {
        Simulation simulation = getSimulationById(simulationSig);
        if (simulation == null) return ResponseResult.error("想定不存在");
        return ResponseResult.success(simulation.getElevationAssets());
    }



}
