package com.gaea.service.agent.impl;

import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.dto.DoctrineDto;
import com.gaea.agent.dto.SmdToOODA;
import com.gaea.agent.pojo.*;
import com.gaea.agentinst.dto.InstanceInfo;
import com.gaea.agentinst.dto.InstanceOODA;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.aop.FieldChange;
import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.cmo.util.TimeUtil;
import com.gaea.cmo.util.UniqueCode;
import com.gaea.doe.dto.VarPath;
import com.gaea.service.agent.*;
import com.gaea.service.camp.CampService;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.user.pojo.LoginUser;
import com.gaea.user.pojo.TenantAgent;
import com.gaea.util.TypeOperation;
import com.gaea.util.neo4j.AgentNeo4jUtil;
import com.mongodb.client.result.DeleteResult;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Lazy;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.*;
import java.util.function.Function;
import java.util.regex.Pattern;
import java.util.stream.Collectors;

/**
 * @Description: 实例服务实现类
 * @Author: lrr
 * @Date: 2024 /1/19 17:21
 */
@Service
public class AgentInstanceServiceImpl implements AgentInstanceService {
    private static final Logger log = LoggerFactory.getLogger(AgentInstanceServiceImpl.class);
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private CampService campService;
    @Autowired
    private AgentService agentService;
    @Autowired
    private TenantAgentService tenantAgentService;
    @Autowired
    private FormationService formationService;
    @Autowired
    private FieldChange fieldChange;

    private ObjectMapper mappers = new ObjectMapper();

    private final SimulationService simulationService;
    private final AgentRunningPatternService agentRunningPatternService;


    private AgentInstance setInstCreateUser(LoginUser loginUser, AgentInstance instance) {
        Audit audit = instance.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit = AuditUtil.setCreateAudit(loginUser, audit);
        instance.setAudit(audit);
        return instance;
    }

    private AgentInstance setInstUpdateUser(LoginUser loginUser, AgentInstance instance) {
        Audit audit = instance.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit = AuditUtil.setUpdateAudit(loginUser, audit);
        instance.setAudit(audit);
        return instance;
    }


    /**
     * 懒加载
     *
     * @param simulationService          想定服务实现类
     * @param agentRunningPatternService 运行样式服务实现类
     */
    @Autowired
    public AgentInstanceServiceImpl(@Lazy SimulationService simulationService, @Lazy AgentRunningPatternService agentRunningPatternService) {
        this.simulationService = simulationService;
        this.agentRunningPatternService = agentRunningPatternService;
    }

    /**
     * 储存实例
     *
     * @param instance
     * @return
     */
    @Override
    public AgentInstance save(AgentInstance instance) {
        return mongoTemplate.save(instance);
    }


    /**
     * 根据id查询实例
     *
     * @param agentId
     * @return
     */
    @Override
    public AgentInstance getAgentInstById(String agentId) {
        return mongoTemplate.findById(agentId, AgentInstance.class);
    }


    /**
     * 分页查询所有实例
     */
    /**
     * 分页查询所有实例
     *
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<AgentInstance> getAllInstance(String pageNum, String pageSize, String campSig, String userId, String agentInstName, String findUserId, String agentType) {
        LoginUser loginUser = getLoginUser(userId);
        Camp camp = campService.getCampByCampId(campSig);
        Boolean isLeader = camp.getIsLeader();
        String iffCode = null;
        if (!isLeader) {
            iffCode = camp.getIffCode();
        }

        //获取租户
        List<String> tenantIds = loginUser.getTenantId();
        List<TenantAgent> tenantAgents = tenantAgentService.getTenantAgentByTenantId(tenantIds);
        List<String> agentKeys = tenantAgents.stream()
                .map(TenantAgent::getAgentKey)
                .collect(Collectors.toList());


        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));

        Query query = new Query();

        if (iffCode != null && !iffCode.equals("")) {
            query = query
                    .addCriteria(Criteria.where("iffcode").is(iffCode));
        }

        //模糊查
        if (agentInstName != null && !agentInstName.equals("")) {
            query.addCriteria(new Criteria().orOperator(
                    Criteria.where("agentName").regex(".*" + agentInstName + ".*"),
                    Criteria.where("instanceName").regex(".*" + agentInstName + ".*"),
                    Criteria.where("agentNameI18n").regex(".*" + agentInstName + ".*")
            ));
        }


        if (findUserId != null && !findUserId.equals("")) {
            query.addCriteria(Criteria.where("audit.createdById").is(findUserId));
        }

        if (agentType != null && !agentType.equals("")) {
            query.addCriteria(Criteria.where("agentType").is(agentType));
        }


        query.addCriteria(Criteria.where("agentKey").in(agentKeys));

        query.with(pageable);

        // 查询分页数据
        List<AgentInstance> agentInstances = mongoTemplate.find(query, AgentInstance.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), AgentInstance.class);

        // 创建并返回Page对象
        return new PageImpl<>(agentInstances, pageable, total);
    }


    /**
     * 根据agentId查询运行样式
     */
    /**
     * 根据agentId查询运行样式
     *
     * @param agentId
     * @return
     */
    @Override
    public AgentRunningPattern getPatternByAgentId(String agentId) {
        Query query = new Query(Criteria.where("patternAgents.agentId").in(agentId));
        return mongoTemplate.findOne(query, AgentRunningPattern.class);
//        return mongoTemplate.findById(agentId, AgentRunningPattern.class);
    }


    /**
     * 判断AgentId对应的实例是否存在
     *
     * @param agentId
     * @return
     */
    @Override
    public boolean isIdExists(String agentId) {
        Query query = new Query();
        query.addCriteria(Criteria.where("_id").is(agentId));
        System.out.println(mongoTemplate.exists(query, AgentInstance.class));
        return mongoTemplate.exists(query, AgentInstance.class);
    }


    /**
     * 根据agentKey查询实例
     *
     * @param agentKey
     * @return
     */
    @Override
    public List<AgentInstance> getInstanceByAgentKey(String agentKey) {
        Query query = new Query(Criteria.where("agentKey").is(agentKey));
        return mongoTemplate.find(query, AgentInstance.class);
    }

    /**
     * 根据父级agentId查询子实例
     *
     * @param agentParentId
     * @return
     */
    @Override
    public List<AgentInstance> getAgentInstByParentId(String agentParentId) {
        Query query = new Query(Criteria.where("asmParentPath").regex(".*" + agentParentId + "/.*"));
        return mongoTemplate.find(query, AgentInstance.class);
    }

    /**
     * 根据父级agentId查询子实例
     *
     * @param agentParentId
     * @return
     */
    @Override
    public List<AgentInstance> getAgentInstByParentIdWithSelf(String agentParentId) {
        Query query = new Query(Criteria.where("asmParentPath").regex(".*" + agentParentId + ".*"));
        return mongoTemplate.find(query, AgentInstance.class);
    }

    /**
     * 清空所有数据
     *
     * @return
     */
    @Override
    public Long deleteAllInst() {
        Query query = new Query();
        DeleteResult deleteResult = mongoTemplate.remove(query, AgentInstance.class);
        return deleteResult.getDeletedCount();
    }

    /**
     * 根据AgentKey添加实例
     *
     * @param agentKey  agent关键字
     * @return InstanceInfo  实例化后的实例信息
     */
    @Override
    @Transactional
    public InstanceInfo saveAgentInstance(String agentKey, String userId) {

        String instanceBatch = TimeUtil.getInstanceBatch();

        //创建要添加的实例列表
        List<AgentInstance> agentInstances = new ArrayList<>();

        LoginUser loginUser = getLoginUser(userId);
        List<String> agentIds = new ArrayList<>();
        List<String> instWarnings = new ArrayList<>();

        //根据Agent获取Agent以及Agent的字级Agent
        Agent agent = agentService.getAgent(agentKey);

        if (agent == null) {
            return null;
        }

        //创建node节点数据列表
        List<AgentInstance> nodes = new ArrayList<>();

        //创建父级实例
        AgentInstance instance = new AgentInstance();
        String parentAgentId = instance.getAgentId();
        instance.setAgentKey(agentKey);


        BeanUtils.copyProperties(agent, instance);
        instance.setAsmParentPath(parentAgentId);
        instance.setDoctrines(agent.getDoctrines());

        //获取父级Agent敌我识别码
        String agentCamp = agent.getAgentCamp();

        Camp camp = campService.getCampByCampId(agentCamp);
        String parentAgentIffCode = "";
        if (camp != null) {
            parentAgentIffCode = camp.getIffCode();
            //设置敌我识别码
            instance.setIffcode(parentAgentIffCode);
        }

        List<Doctrine> parentDoctrines = agent.getDoctrines();
        if (parentDoctrines != null) {
            for (Doctrine doctrine : parentDoctrines) {
                doctrine.setDoctSignature("doctsig_" + SnowflakeIdGenerator.getInstance().nextId());
                doctrine.setDoctOwnerAgentId(instance.getAgentId());
            }
        }

        //储存
        instance.setDoctrines(parentDoctrines);
        instance.setInstanceNodeType(0);
        instance.setInstanceName(agent.getAgentName() + "_" + instanceBatch + "_实例" + UniqueCode.generate());
        instance.setAgentCamp(agentCamp);
        instance = setInstCreateUser(loginUser, instance);
        agentInstances.add(instance);
        nodes.add(instance);


        agentIds.add(instance.getAgentId());

        //获取子Agent
        List<SubAgent> subagents = agent.getSubagents();
        int i = 1;
        if (subagents != null && subagents.size() > 0) {
            for (SubAgent subagent : subagents) {
                i++;
                List<ChildVolumeOffset> childVolumeOffsets = subagent.getChildVolumeOffsets();

                Agent agentChild = agentService.getAgent(subagent.getAgentChild());
                if (agentChild == null) {
                    instWarnings.add(subagent.getAgentChild() + "未找到");
                    continue;
                }
                //获取子级Agent敌我识别码
                String agentChildCamp = agentChild.getAgentCamp();
                Camp campChild = campService.getCampByCampId(agentChildCamp);
                String childAgentIffCode = "";
                if (campChild != null) {
                    childAgentIffCode = campChild.getIffCode();
                    if (!parentAgentIffCode.equals(childAgentIffCode)) {
                        instWarnings.add(agent.getAgentName() + "与" + agentChild.getAgentName() + "敌我识别码不一致");
                    }
                }

                for (ChildVolumeOffset childVolumeOffset : childVolumeOffsets) {

                    //储存子Agent
                    instance = new AgentInstance();
                    String childAgentId = instance.getAgentId();

                    instance.setAgentKey(subagent.getAgentChild());
                    agentIds.add(instance.getAgentId());
                    BeanUtils.copyProperties(agentChild, instance);
                    BeanUtils.copyProperties(childVolumeOffset, instance);
                    instance.setAgentOffsetKey(childVolumeOffset.getOffsetKey());
                    instance.setAsmKey(subagent.getAsmKey());
                    instance.setAsmParentPath(parentAgentId + "/" + childAgentId);
                    List<Doctrine> doctrines = agentChild.getDoctrines();
                    if (doctrines != null) {
                        for (Doctrine doctrine : doctrines) {
                            doctrine.setDoctSignature("doctsig_" + SnowflakeIdGenerator.getInstance().nextId());
                            doctrine.setDoctOwnerAgentId(instance.getAgentId());
                        }
                    }
                    instance.setDoctrines(doctrines);
                    instance.setAgentJetdsCodes(agent.getAgentJetdsCodes());
                    //设置敌我识别码
                    instance.setIffcode(childAgentIffCode);
                    instance.setInstanceName(agentChild.getAgentName() + "_" + instanceBatch + "_实例" + UniqueCode.generate());
                    instance.setInstanceNodeType(2);
                    instance.setAgentCamp(agentChild.getAgentCamp());
                    instance = setInstCreateUser(loginUser, instance);

                    agentInstances.add(instance);
                    nodes.add(instance);
                }

            }
        }

        //批量添加实例
        mongoTemplate.insertAll(agentInstances);

        //将实例储存在neo4j中
        try {
            AgentNeo4jUtil.createNodesAndRelationships(nodes);
        } catch (Exception e) {
            log.error("实例储存到neo4j中失败,但不影响实例化结果");
        }

        InstanceInfo instanceInfo = new InstanceInfo();
        instanceInfo.setAgentIds(agentIds);
        instanceInfo.setInstWarnings(instWarnings);

        return instanceInfo;
    }


    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getLoginUser(String userId) {
        try {
            return mongoTemplate.findById(userId, LoginUser.class);
        } catch (IllegalArgumentException e) {
            e.printStackTrace();
            return null;
        }
    }


    /**
     * 根据AgentKey修改实例
     *
     * @param agent
     * @return
     */
    @Override
    public void updateAgentInstance(Agent agent, String userId) {
        LoginUser loginUser = getLoginUser(userId);
        List<String> agentIds = new ArrayList<>();


        //2 根据AgentKey查询实例
        List<AgentInstance> instances = getInstanceByAgentKey(agent.getAgentKey());
        if (instances == null) {
            return;
        }

        //创建node节点数据列表,此处为了修改neo4j中的数据做准备
        List<AgentInstance> nodes = new ArrayList<>();

        //3 获取父级Agent敌我识别码,根据AgentData中的参与方获取
        String agentCamp = agent.getAgentCamp();
        String parentAgentIffCode = "";
        Camp camp = campService.getCampByCampId(agentCamp);
        if (camp != null) {
            parentAgentIffCode = camp.getIffCode();
        }

        //4 获取父级Agent的所有条令,因为实例中的条令是从AgentData获取到的
        List<Doctrine> parentDoctrines = agent.getDoctrines();


        //5 开始修改父级实例
        for (AgentInstance instance : instances) {
            //5.1 获取实例Id
            String parentAgentId = instance.getAgentId();
            Audit audit = instance.getAudit();

            //5.2 参照AgentData修改实例
            BeanUtils.copyProperties(agent, instance);

            audit = AuditUtil.setUpdateAudit(loginUser, audit);
            instance.setAudit(audit);

            //5.3 由于根据AgentData修改了实例,agentData的条令中有绑定实例Id,所以需要重新设置一下条令
            if (parentDoctrines != null) {
                for (Doctrine doctrine : parentDoctrines) {
                    doctrine.setDoctOwnerAgentId(parentAgentId);
                }
            }
            instance.setDoctrines(parentDoctrines);

            //5.3 设置敌我识别码
            instance.setIffcode(parentAgentIffCode);

            //5.4 储存
            instance = save(instance);
            nodes.add(instance);
            agentIds.add(instance.getAgentId());
        }
    }


    /**
     * 根据Id删除实例
     *
     * @param instId
     * @return
     */
    @Override
    public Long deleteInstanceById(String instId) {
        //获取实例判断实例是父级实例还是子级实例
        AgentInstance inst = getAgentInstById(instId);

        if (inst == null) {
            return null;
        }

        //根据实例Id查询运行样式
        Query patternQuery = new Query(Criteria.where("patternAgents.agentId").is(instId));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(patternQuery, AgentRunningPattern.class);
        List<String> patternSigs = agentRunningPatterns.stream().map(AgentRunningPattern::getPatternSig).collect(Collectors.toList());

        //根据运行样式Id删除想定下的运行样式
        Query simQuery = new Query(Criteria.where("runningPatterns.patternSigRef").in(patternSigs));
        List<Simulation> simulations = mongoTemplate.find(simQuery, Simulation.class);
        if (!simulations.isEmpty()) {
            for (Simulation simulation : simulations) {
                List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
                List<RunningPattern> agentRunningPattern = new ArrayList<>();
                for (RunningPattern runningPattern : runningPatterns) {
                    if (!patternSigs.contains(runningPattern.getPatternSigRef())) {
                        agentRunningPattern.add(runningPattern);
                    } else {
                        List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                        List<PatternAgentUpdate> agentPatternAgentUpdates = new ArrayList<>(patternAgentUpdates);
                        for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                            if (instId.equals(patternAgentUpdate.getPatternAgentInstId())) {
                                agentPatternAgentUpdates.remove(patternAgentUpdate);
                            }
                        }
                        runningPattern.setPatternAgentUpdates(agentPatternAgentUpdates);
                        agentRunningPattern.add(runningPattern);
                    }
                }
                simulation.setRunningPatterns(agentRunningPattern);
                simulationService.saveSimulation(simulation);
            }
        }


        //删除运行样式
        //判断实例是否为子级实例
        if (inst.getAsmParentPath().contains("/")) {
            System.out.println("删除运行样式中的子级实例");
            //删除子级实例
            for (AgentRunningPattern agentRunningPattern : agentRunningPatterns) {
                List<PatternAgent> patternAgents = agentRunningPattern.getPatternAgents();
                List<PatternAgent> patternAgents1 = new ArrayList<>(patternAgents);
                for (PatternAgent patternAgent : patternAgents) {
                    if (patternAgent.getAgentId().equals(instId))
                        patternAgents1.remove(patternAgent);
                }
                agentRunningPattern.setPatternAgents(patternAgents1);
                agentRunningPatternService.updateAgentPattern(agentRunningPattern);
            }
        } else {
            System.out.println("删除运行样式");
            mongoTemplate.remove(patternQuery, AgentRunningPattern.class);
        }


        AgentInstance agentInstances = mongoTemplate.findById(instId, AgentInstance.class);
        Query childQuery = new Query(Criteria.where("asmParentPath").regex(Pattern.compile(instId)));
        List<AgentInstance> childInst = mongoTemplate.find(childQuery, AgentInstance.class);
        List<String> collect = childInst.stream()
                .map(AgentInstance::getAgentId)
                .collect(Collectors.toList());
        collect.add(instId);

        //删除编队中的实例(如果存在的话)
        for (String agentId : collect) {
            formationService.deleteMemberFromAllFormation(agentId);
        }


        //删除实例
        Query query = new Query(Criteria.where("_id").is(instId));
        DeleteResult deleteResult = mongoTemplate.remove(query, AgentInstance.class);

        //删除子级实例
        DeleteResult deleteChildrenResult = mongoTemplate.remove(childQuery, AgentInstance.class);

        return deleteResult.getDeletedCount() + deleteChildrenResult.getDeletedCount();
    }

    /**
     * 导入实例
     *
     * @param agentInstances
     * @return
     */
    @Override
    public Map<String, String> inputBatchAgentInstance(Set<AgentInstance> agentInstances, Map<String, String> agentKeyMap, String userId) {
        LoginUser loginUser = getLoginUser(userId);

        agentInstances = agentInstances.stream()
                .filter(Objects::nonNull)
                .collect(Collectors.toSet());

        Set<AgentInstance> originalAgentInst = new HashSet<>();
        try {
            ObjectMapper mapper = new ObjectMapper();
            String json = mapper.writeValueAsString(agentInstances);
            originalAgentInst = mapper.readValue(json, new TypeReference<Set<AgentInstance>>() {
            });
        } catch (Exception e) {
            throw new RuntimeException("创建AgentInstance深拷贝失败", e);
        }

        Map<String, String> agentIdMap = new HashMap<>();


        for (AgentInstance instance : agentInstances) {
            if (instance == null) {
                continue;
            }
            //设置新的AgentId
            String newAgentId = SnowflakeIdGenerator.getInstance().nextId().toString();
            agentIdMap.put(instance.getAgentId(), newAgentId);
            instance.setAgentId(newAgentId);
        }

        for (AgentInstance instance : agentInstances) {
            if (instance == null) {
                continue;
            }

            //设置新的AgentKey
            String oldAgentKey = instance.getAgentKey();
            String agentKey = agentKeyMap.get(oldAgentKey);
            instance.setAgentKey(agentKey);

            //设置新的参与方信息与敌我识别码
            Agent agent = agentService.getAgent(agentKey);
            BeanUtils.copyProperties(agent, instance);

            //设置新的模型url
//            List<ModelUrlSymbol> modelUrlSymbols = instance.getModelUrlSymbols();
//            if (modelUrlSymbols != null) {
//                modelUrlSymbols.get(0).setSymbolName(agent.getModel().getThumbnail().getUrl());
//            }
            instance.setModelUrlSymbols(agent.getModelUrlSymbols());

            //设置asmParentPath
            String asmParentPath = instance.getAsmParentPath();
            String[] paths = asmParentPath.split("/");
            List<String> pathList = Arrays.asList(paths);
            StringBuilder newAsmParentPath = new StringBuilder();
            for (int i = 0; i < pathList.size(); i++) {
                String path = pathList.get(i);
                path = agentIdMap.get(path);
                newAsmParentPath.append(path);
                if (i != pathList.size() - 1) {
                    newAsmParentPath.append("/");
                }
            }

            instance.setAsmParentPath(newAsmParentPath.toString());

            List<Doctrine> doctrines = instance.getDoctrines();
            for (Doctrine doctrine : doctrines) {
                doctrine.setDoctOwnerAgentId(instance.getAgentId());
            }


            //设置新的创建时间
            Audit audit = instance.getAudit();
            audit = AuditUtil.setCreateAudit(loginUser, audit);
            instance.setAudit(audit);


            //添加实例
            instance = save(instance);
        }

        fieldChange.saveFieldChange(originalAgentInst, agentInstances);
        return agentIdMap;
    }


    /**
     * 修改实例
     *
     * @param agentInstance
     * @return
     */
    @Override
    public AgentInstance updateInst(AgentInstance agentInstance) {
        return mongoTemplate.save(agentInstance);
    }


    /**
     * 获取实例与实例之间的Ooda环
     *
     * @param instId1
     * @param instId2
     * @return
     */
    @Override
    public InstanceOODA getInstOoda(String instId1, String instId2) {
        // 获取实例信息
        AgentInstance instance1 = mongoTemplate.findById(instId1, AgentInstance.class);
        AgentInstance instance2 = mongoTemplate.findById(instId2, AgentInstance.class);

        // 获取Agent的信息
        Agent agent1 = agentService.getAgent(instance1.getAgentKey());
        Agent agent2 = agentService.getAgent(instance2.getAgentKey());

        // 获取感知域信息并分组
        Function<Agent, Map<Integer, List<Smd>>> groupSmdsByFrqusage = agent ->
                agent.getFldmds().stream()
                        .flatMap(fldmd -> fldmd.getSmds().stream())
                        .collect(Collectors.groupingBy(Smd::getFrqusage));

        Map<Integer, List<Smd>> groupedSmd1 = groupSmdsByFrqusage.apply(agent1);
        Map<Integer, List<Smd>> groupedSmd2 = groupSmdsByFrqusage.apply(agent2);

        // 获取OODA并分组
        Function<Agent, Map<Integer, List<OODA>>> groupOodasByOodaUsageFilter = agent ->
                agent.getOodas().stream()
                        .collect(Collectors.groupingBy(OODA::getOodaUsageFilter));

        Map<Integer, List<OODA>> groupedOodas1 = groupOodasByOodaUsageFilter.apply(agent1);
        Map<Integer, List<OODA>> groupedOodas2 = groupOodasByOodaUsageFilter.apply(agent2);

        // 获取ooda与感知域对应的信息
        Function<Map<Integer, List<Smd>>, Function<Map<Integer, List<OODA>>, List<SmdToOODA>>> buildRelation =
                smdsMap -> oodasMap ->
                        oodasMap.entrySet().stream()
                                .filter(entry -> smdsMap.containsKey(entry.getKey()))
                                .map(entry -> {
                                    SmdToOODA smdToOODA = new SmdToOODA();
                                    smdToOODA.setSmds(smdsMap.get(entry.getKey()));
                                    smdToOODA.setOodas(entry.getValue());
                                    return smdToOODA;
                                })
                                .collect(Collectors.toList());

        List<SmdToOODA> relation1 = buildRelation.apply(groupedSmd1).apply(groupedOodas2);
        List<SmdToOODA> relation2 = buildRelation.apply(groupedSmd2).apply(groupedOodas1);

        // 构建InstanceOODA对象
        InstanceOODA instanceOODA1 = new InstanceOODA();
        instanceOODA1.setInstance1Id(instance1.getAgentId());
        instanceOODA1.setInstance1Name(instance1.getInstanceName());
        instanceOODA1.setInst1AgentName(instance1.getAgentName());
        instanceOODA1.setInstance2Id(instance2.getAgentId());
        instanceOODA1.setInstance2Name(instance2.getInstanceName());
        instanceOODA1.setInst2AgentName(instance2.getAgentName());
        instanceOODA1.setInst1ToInst2(relation1);
        instanceOODA1.setInst2ToInst1(relation2); // 注意这里应该是inst2ToInst1

        return instanceOODA1;
    }


    /**
     * 获取Agent与Agent之间的Ooda环
     *
     * @param agentKey1
     * @param agentKey2
     * @return
     */
    @Override
    public InstanceOODA getAgentOoda(String agentKey1, String agentKey2) {

        // 获取Agent的信息
        Agent agent1 = agentService.getAgent(agentKey1);
        Agent agent2 = agentService.getAgent(agentKey2);

        // 获取感知域信息并分组
        Function<Agent, Map<Integer, List<Smd>>> groupSmdsByFrqusage = agent ->
                agent.getFldmds().stream()
                        .flatMap(fldmd -> fldmd.getSmds().stream())
                        .collect(Collectors.groupingBy(Smd::getFrqusage));

        Map<Integer, List<Smd>> groupedSmd1 = groupSmdsByFrqusage.apply(agent1);
        Map<Integer, List<Smd>> groupedSmd2 = groupSmdsByFrqusage.apply(agent2);

        // 获取OODA并分组
        Function<Agent, Map<Integer, List<OODA>>> groupOodasByOodaUsageFilter = agent ->
                agent.getOodas().stream()
                        .collect(Collectors.groupingBy(OODA::getOodaUsageFilter));

        Map<Integer, List<OODA>> groupedOodas1 = groupOodasByOodaUsageFilter.apply(agent1);
        Map<Integer, List<OODA>> groupedOodas2 = groupOodasByOodaUsageFilter.apply(agent2);

        // 获取ooda与感知域对应的信息
        Function<Map<Integer, List<Smd>>, Function<Map<Integer, List<OODA>>, List<SmdToOODA>>> buildRelation =
                smdsMap -> oodasMap ->
                        oodasMap.entrySet().stream()
                                .filter(entry -> smdsMap.containsKey(entry.getKey()))
                                .map(entry -> {
                                    SmdToOODA smdToOODA = new SmdToOODA();
                                    smdToOODA.setSmds(smdsMap.get(entry.getKey()));
                                    smdToOODA.setOodas(entry.getValue());
                                    return smdToOODA;
                                })
                                .collect(Collectors.toList());

        List<SmdToOODA> relation1 = buildRelation.apply(groupedSmd1).apply(groupedOodas2);
        List<SmdToOODA> relation2 = buildRelation.apply(groupedSmd2).apply(groupedOodas1);

        // 构建InstanceOODA对象
        InstanceOODA instanceOODA1 = new InstanceOODA();
        instanceOODA1.setAgentKey1(agentKey1);
        instanceOODA1.setInst1AgentName(agent1.getAgentName());
        instanceOODA1.setAgentKey2(agentKey2);
        instanceOODA1.setInst2AgentName(agent2.getAgentName());
        instanceOODA1.setInst1ToInst2(relation1);
        instanceOODA1.setInst2ToInst1(relation2); // 注意这里应该是inst2ToInst1

        return instanceOODA1;
    }

    /**
     * 修改实例下的条令
     *
     * @param doctrineDto
     * @return
     */
    @Override
    public AgentInstance updateDoctrineFromInst(DoctrineDto doctrineDto) {
        AgentInstance instance = mongoTemplate.findById(doctrineDto.getAgentId(), AgentInstance.class);

        List<Doctrine> doctrines = instance.getDoctrines();

        for (int i = 0; i < doctrines.size(); i++) {
            Doctrine doctrine = doctrines.get(i);
            if (doctrine.getDoctSignature().equals(doctrineDto.getDoctSignature())) {
                BeanUtils.copyProperties(doctrineDto, doctrine);
                doctrines.set(i, doctrine);
                break;
            }

        }
        instance = mongoTemplate.save(instance);
        return instance;
    }

    @Override
    public List<VarPath> getInputVar(String agentId, String simulationId, String varType) {
        List<VarPath> varPaths = new ArrayList<>();
        TypeOperation operation = new TypeOperation(this, agentService, simulationService, agentRunningPatternService);

        switch (varType) {
            case "AgentVar":
                varPaths = operation.executeAgentVar(agentId);
                break;
            case "AgentPOI":
                break;
            case "AgentActionVar":
                varPaths = operation.executeAgentActionVar(agentId);
                break;
            case "AgentDynInput":
                varPaths = operation.executeAgentDynInput(agentId);
                break;
            case "AgentFieldInput":
                varPaths = operation.executeAgentFieldInput(agentId);
                break;
            case "AgentSmdInput":
                varPaths = operation.executeAgentSmdInput(agentId);
                break;
            case "AgentFence":
                break;
            case "AgentWpk":
                break;
            case "AgentWpkIndex":
                varPaths = operation.executeAgentWpkIndex(agentId, simulationId);
                break;
            case "patternBasicSettings":
                varPaths = operation.executePatternBasicSettings(agentId, simulationId);
                break;
// 添加更多类型的操作类...
            default:
                return null;
        }
        return varPaths;
    }

    /**
     * 批量创建实例
     * @param agentKey
     * @param num
     * @param userId
     * @return
     */
    @Override
    public InstanceInfo saveBatchAgentInstance(String agentKey, int num, String userId) {
        String instanceBatch = TimeUtil.getInstanceBatch();

        //创建要添加的实例列表
        List<AgentInstance> agentInstances = new ArrayList<>();

        LoginUser loginUser = getLoginUser(userId);
        List<String> agentIds = new ArrayList<>();
        List<String> instWarnings = new ArrayList<>();

        //根据Agent获取Agent以及Agent的字级Agent
        Agent agent = agentService.getAgent(agentKey);

        if (agent == null) {
            return null;
        }
        int j = 0;
        for (int i = 0; i < num; i++) {
            j++;
            //创建node节点数据列表
            List<AgentInstance> nodes = new ArrayList<>();

            //创建父级实例
            AgentInstance instance = new AgentInstance();
            String parentAgentId = instance.getAgentId();
            instance.setAgentKey(agentKey);


            BeanUtils.copyProperties(agent, instance);
            instance.setAsmParentPath(parentAgentId);
            instance.setDoctrines(agent.getDoctrines());

            //获取父级Agent敌我识别码
            String agentCamp = agent.getAgentCamp();

            Camp camp = campService.getCampByCampId(agentCamp);
            String parentAgentIffCode = "";
            if (camp != null) {
                parentAgentIffCode = camp.getIffCode();
                //设置敌我识别码
                instance.setIffcode(parentAgentIffCode);
            }

            List<Doctrine> parentDoctrines = agent.getDoctrines();
            if (parentDoctrines != null) {
                for (Doctrine doctrine : parentDoctrines) {
                    doctrine.setDoctSignature("doctsig_" + SnowflakeIdGenerator.getInstance().nextId());
                    doctrine.setDoctOwnerAgentId(instance.getAgentId());
                }
            }

            //储存
            instance.setDoctrines(parentDoctrines);
            instance.setInstanceNodeType(0);
            instance.setInstanceName(agent.getAgentName() + "_" + instanceBatch +   "_实例" + UniqueCode.generate());
            instance.setAgentCamp(agentCamp);
            instance = setInstCreateUser(loginUser, instance);
            agentInstances.add(instance);
            nodes.add(instance);


            agentIds.add(instance.getAgentId());

            //获取子Agent
            List<SubAgent> subagents = agent.getSubagents();

            if (subagents != null && subagents.size() > 0) {
                for (SubAgent subagent : subagents) {

                    List<ChildVolumeOffset> childVolumeOffsets = subagent.getChildVolumeOffsets();

                    Agent agentChild = agentService.getAgent(subagent.getAgentChild());
                    if (agentChild == null) {
                        instWarnings.add(subagent.getAgentChild() + "未找到");
                        continue;
                    }
                    //获取子级Agent敌我识别码
                    String agentChildCamp = agentChild.getAgentCamp();
                    Camp campChild = campService.getCampByCampId(agentChildCamp);
                    String childAgentIffCode = "";
                    if (campChild != null) {
                        childAgentIffCode = campChild.getIffCode();
                        if (!parentAgentIffCode.equals(childAgentIffCode)) {
                            instWarnings.add(agent.getAgentName() + "与" + agentChild.getAgentName() + "敌我识别码不一致");
                        }
                    }

                    for (ChildVolumeOffset childVolumeOffset : childVolumeOffsets) {
                        j++;
                        //储存子Agent
                        instance = new AgentInstance();
                        String childAgentId = instance.getAgentId();

                        instance.setAgentKey(subagent.getAgentChild());
                        agentIds.add(instance.getAgentId());
                        BeanUtils.copyProperties(agentChild, instance);
                        BeanUtils.copyProperties(childVolumeOffset, instance);
                        instance.setAgentOffsetKey(childVolumeOffset.getOffsetKey());
                        instance.setAsmKey(subagent.getAsmKey());
                        instance.setAsmParentPath(parentAgentId + "/" + childAgentId);
                        List<Doctrine> doctrines = agentChild.getDoctrines();
                        if (doctrines != null) {
                            for (Doctrine doctrine : doctrines) {
                                doctrine.setDoctSignature("doctsig_" + SnowflakeIdGenerator.getInstance().nextId());
                                doctrine.setDoctOwnerAgentId(instance.getAgentId());
                            }
                        }
                        instance.setDoctrines(doctrines);
                        instance.setAgentJetdsCodes(agent.getAgentJetdsCodes());
                        //设置敌我识别码
                        instance.setIffcode(childAgentIffCode);
                        instance.setInstanceName(agent.getAgentName()+ "_"  + instanceBatch +  "_实例" + UniqueCode.generate());
                        instance.setInstanceNodeType(2);
                        instance.setAgentCamp(agentChild.getAgentCamp());
                        instance = setInstCreateUser(loginUser, instance);

                        agentInstances.add(instance);
                        nodes.add(instance);
                    }

                }
            }


            //将实例储存在neo4j中
            try {
                AgentNeo4jUtil.createNodesAndRelationships(nodes);
            } catch (Exception e) {
                log.error("实例储存到neo4j中失败,但不影响实例化结果");
            }
        }

        //批量添加实例
        mongoTemplate.insertAll(agentInstances);

        InstanceInfo instanceInfo = new InstanceInfo();
        instanceInfo.setAgentIds(agentIds);
        instanceInfo.setInstWarnings(instWarnings);

        return instanceInfo;
    }

    /**
     * 判断是否有权限对实例进行修改
     * @param agentInstSig
     * @param userId
     * @return
     */
    @Override
    public boolean isAccess(String agentInstSig, String userId) {
        AgentInstance instance = mongoTemplate.findById(agentInstSig, AgentInstance.class);
        String createdById = instance.getAudit().getCreatedById();
        return userId.equals(createdById);
    }


}
