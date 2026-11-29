package com.gaea.service.agent.impl;


import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.ObjectMapper;
import com.gaea.agent.pojo.*;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.dto.PatternWayPointDto;
import com.gaea.agentpattern.pojo.*;
import com.gaea.aop.FieldChange;
import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.cmo.util.GaeactorUtil;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.SnowflakeIdGenerator;
import com.gaea.doe.gaeactor.AgentPatternDto;
import com.gaea.service.agent.*;
import com.gaea.simulation.dto.InputSimDto;
import com.gaea.agentinst.pojo.Formation;
import com.gaea.agentinst.pojo.FormationMember;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.user.pojo.LoginUser;
import com.gaea.util.CommonUtil;
import com.google.gson.Gson;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.context.annotation.Lazy;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.*;
import java.util.function.Function;
import java.util.stream.Collectors;

/**
 * @description 运行样式服务实现类
 * @Author lrr
 * @Date 2023 /9/7 15:28
 */
@Service
public class AgentRunningPatternServiceImpl implements AgentRunningPatternService {

    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private AgentInstanceService agentInstanceService;
    @Autowired
    private AgentService agentService;
    @Autowired
    private FormationService formationService;
    @Autowired
    private GaeactorUtil gaeactorUtil;
    @Autowired
    private FieldChange fieldChange;

    private final SimulationService simulationService;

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
     * Instantiates a new Agent running pattern service.
     *
     * @param simulationService the simulation service
     */
    @Autowired
    public AgentRunningPatternServiceImpl(@Lazy SimulationService simulationService) {
        this.simulationService = simulationService;
    }


    /**
     * 添加Agent运行样式
     *
     * @param agentRunningPattern
     * @return
     */
    @Override
    public AgentRunningPattern saveAgentPattern(AgentRunningPattern agentRunningPattern, String userId) {
        LoginUser user = getCurrentUser(userId);
        Audit audit = agentRunningPattern.getAudit();
        audit = AuditUtil.setCreateAudit(user, audit);
        agentRunningPattern.setAudit(audit);
        return mongoTemplate.save(agentRunningPattern);
    }

    /**
     * 查询所有Agent运行样式
     *
     * @return
     */
    @Override
    public List<AgentRunningPattern> getAllAgentPattern() {
        return mongoTemplate.findAll(AgentRunningPattern.class);
    }

    /**
     * 根据id查询Agent运行样式
     *
     * @param id
     * @return
     */
    @Override
    public AgentRunningPattern getAgentPattern(String id) {
        return mongoTemplate.findById(id, AgentRunningPattern.class);
    }

    /**
     * 删除Agent运行样式
     *
     * @param id
     * @return
     */
    @Override
    public boolean deleteAgentPattern(String id) {
        DeleteResult result = mongoTemplate.remove(new Query(Criteria.where("_id").is(id)), AgentRunningPattern.class);
        return result.getDeletedCount() > 0;
    }

    /**
     * 批量添加Agent运行样式
     *
     * @param agentRunningPatterns
     * @return
     */
    @Override
    public Map<String, String> inputBatchAgentRunningPattern(Set<AgentRunningPattern> agentRunningPatterns, Map<String, String> agentIdMap) {
        Map<String, String> patternSigMap = new HashMap<>();
        // 先过滤掉 null 元素
        agentRunningPatterns = agentRunningPatterns.stream()
                .filter(Objects::nonNull)
                .collect(Collectors.toSet());

        Set<AgentRunningPattern> originalAgentPat = new HashSet<>();
        try {
            ObjectMapper mapper = new ObjectMapper();
            String json = mapper.writeValueAsString(agentRunningPatterns);
            originalAgentPat = mapper.readValue(json, new TypeReference<Set<AgentRunningPattern>>() {
            });
        } catch (Exception e) {
            throw new RuntimeException("创建AgentInstance深拷贝失败", e);
        }


        for (AgentRunningPattern runningPattern : agentRunningPatterns) {
            if (runningPattern == null || runningPattern.getPatternSig() == null) {
                continue;
            }
            String newSig = "pttn_" + SnowflakeIdGenerator.getInstance().nextId().toString();
            patternSigMap.put(runningPattern.getPatternSig(), newSig);
            runningPattern.setPatternSig(newSig);
            List<PatternAgent> patternAgents = runningPattern.getPatternAgents();
            if (patternAgents == null || patternAgents.isEmpty()) {
                continue;
            }
            for (PatternAgent patternAgent : patternAgents) {
                String agentId = agentIdMap.get(patternAgent.getAgentId());
                if (agentId == null) {
                    continue;
                }
                patternAgent.setAgentId(agentId);
                AgentInstance inst = agentInstanceService.getAgentInstById(agentId);
                patternAgent.setIffcode(inst.getIffcode());
                patternAgent.setAsmParentPath(inst.getAsmParentPath());
                patternAgent.setAgentKey(inst.getAgentKey());
            }
            runningPattern.setPatternAgents(patternAgents);
            updateAgentPattern(runningPattern);
        }
        fieldChange.saveFieldChange(originalAgentPat, agentRunningPatterns);
        return patternSigMap;
    }

    /**
     * 导入实例到想定
     * 并设置路径
     *
     * @param inputSimInfo
     * @return
     */
    @Override
    public Simulation inputAgentInstWithWps(InputSimDto inputSimInfo) {
        //1、获取实例ID和想定Id
        String parentAgentId = inputSimInfo.getAgentId();
        String simulationSig = inputSimInfo.getSimulationSig();
        Double lonOffset = inputSimInfo.getLonOffset();
        Double latOffset = inputSimInfo.getLatOffset();


        //2、获取想定中所有的运行样式
        Simulation simulation = simulationService.getSimulationById(simulationSig);
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<RunningPattern> newRunningPatterns = new ArrayList<>(runningPatterns);  //想定中新的运行样式列表

        //3、获取所有需要导入的实例Id,如果需要导入的实例为父级实例，则需要将其子级实例一起导入
        List<AgentInstance> agentInstances = agentInstanceService.getAgentInstByParentIdWithSelf(parentAgentId);
        List<PatternAgent> patternAgents = new ArrayList<>();
        List<String> pathList = new ArrayList<>();

        //4、开始导入实例到想定中
        a:
        for (AgentInstance agentInstance : agentInstances) {
            //4.1、创建需要导入实例的PatternAgent,并获取实例的父级实例Id列表
            String agentId = agentInstance.getAgentId();

            //4.2 判断实例是否已经在想定中，如果已经在则直接跳过创建，不创建新的
            for (RunningPattern runningPattern : runningPatterns) {
                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                    if (agentId.equals(patternAgentUpdate.getPatternAgentInstId())) {
                        continue a;
                    }
                }
            }

            //4.3 如果实例没有在想定中，则需要进行创建
            PatternAgent patternAgent = new PatternAgent();
            Agent agent = agentService.getAgent(agentInstance.getAgentKey());

            //4.3.1 设置运行样式的wps
            PatternWayPoint patternWayPoint = inputSimInfo.getPatternWayPoint();
            List<PatternWayPoint> waypoints = new ArrayList<>();

            if (patternWayPoint == null && agent != null && agent.getWaypoints() != null && !agent.getWaypoints().isEmpty()) {
                for (AgentWaypoint agentWaypoint : agent.getWaypoints()) {
                    PatternWayPoint waypoint = new PatternWayPoint();
                    for (Waypoint wps : agentWaypoint.getWps()) {
                        List<Double> wpsCore = wps.getWpsCore();
                        wpsCore.set(0, wpsCore.get(0) + lonOffset);
                        wpsCore.set(1, wpsCore.get(1) + latOffset);
                    }
                    BeanUtils.copyProperties(agentWaypoint, waypoint);
                    waypoints.add(waypoint);
                }
            } else {
                waypoints.add(patternWayPoint);
            }


            //4.3.2 设置运行样式的装备分类码
            if (agent != null || agent.getAgentJetdsCodes() != null || agent.getAgentJetdsCodes().get(0) != null) {
                patternAgent.setAgentLabel(agent.getAgentJetdsCodes().get(0).getAgentJetdsCode());
            }

            //4.3.3 判断实例是否为子实例,如果为子实例则需要设置偏移量,并获取实例的父级实例Id列表
            String asmParentPath = agentInstance.getAsmParentPath();
            if (asmParentPath.contains("/")) {
                AsmOffset asmOffset = new AsmOffset();

                //获取父级实例信息
                String[] path = asmParentPath.split("/");
                pathList = Arrays.asList(path);  //父级实例Id列表
                int index = pathList.indexOf(agentId);
                String pathIndex = pathList.get(index - 1);
                AgentInstance parentAgentInstance = agentInstanceService.getAgentInstById(pathIndex);
                Agent parentAgent = agentService.getAgent(parentAgentInstance.getAgentKey());
                List<SubAgent> subagents = parentAgent.getSubagents();

                //获取指定实例相对与父级Agent的偏移量
                for (SubAgent subAgent : subagents) {
                    if (agent.getAgentKey().equals(subAgent.getAgentChild())) {
                        List<ChildVolumeOffset> childVolumeOffsets = subAgent.getChildVolumeOffsets();
                        for (ChildVolumeOffset childVolumeOffset : childVolumeOffsets) {
                            if (agentInstance.getAgentOffsetKey().equals(childVolumeOffset.getOffsetKey())) {
                                BeanUtils.copyProperties(childVolumeOffset, asmOffset);
                            }
                        }

                    }
                }
                patternAgent.setAsmOffsets(asmOffset);
            }
            //4.3.4 设置样式其他参数
            BeanUtils.copyProperties(agentInstance, patternAgent);
//            patternAgent.setAsmParentPath(agentInstance.getAsmParentPath());
            patternAgent.setWaypoints(waypoints);
            patternAgent.setAgentId(agentId);
//            patternAgent.setIffcode(agentInstance.getIffcode());
//            patternAgent.setInstanceName(agentInstance.getInstanceName());
            patternAgents.add(patternAgent);
        }

        //5、获取该实例的组装关系下所有的实例Id,
        Set<String> agentIds = new HashSet<>();

        //5.1 获取指定实例的子级实例Id列表
        List<AgentInstance> agentInst = agentInstanceService.getAgentInstByParentIdWithSelf(parentAgentId);
        List<String> childIds = agentInst.stream()
                .map(AgentInstance::getAgentId)
                .collect(Collectors.toList());
        agentIds.addAll(pathList);
        agentIds.addAll(childIds);


        //6、将想定下该实例的组装关系的所有的运行样式整合为一个, 并添加当前实例到运行样式中（此处整合的是想定数据结构中样式的引用）
        RunningPattern runPattern = new RunningPattern(); //整合好的运行样式
        List<PatternAgentUpdate> newPatternAgentUpdates = runPattern.getPatternAgentUpdates();
        if (newPatternAgentUpdates == null) {
            newPatternAgentUpdates = new ArrayList<>();
        }
        List<String> patternIds = new ArrayList<>(); //需要整合的运行样式的Id列表
        p:
        for (RunningPattern runningPattern : runningPatterns) {
            if (patternIds.contains(runningPattern.getPatternSigRef())) {
                continue p;
            }
            List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                if (agentIds.contains(patternAgentUpdate.getPatternAgentInstId())) {
                    patternIds.add(runningPattern.getPatternSigRef());
                    newPatternAgentUpdates.addAll(patternAgentUpdates);
                    int index = newRunningPatterns.indexOf(runningPattern);
                    if (index >= 0) {
                        newRunningPatterns.remove(runningPattern);
                    }
                }
            }
        }

        //7、获取该实例组装关系的运行样式（一个组装关系对应一个运行样式）（此处整合的是运行样式库中的样式）
        Query query = new Query(Criteria.where("_id").in(patternIds));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query, AgentRunningPattern.class);
        mongoTemplate.remove(query, AgentRunningPattern.class);

        //7.1 将想定下该实例的组装关系的所有的运行样式整合为一个
        AgentRunningPattern agentRunningPattern = new AgentRunningPattern();
        List<PatternAgent> newPatternAgentList = new ArrayList<>();
        List<String> patternSigs = new ArrayList<>();
        if (agentRunningPatterns != null && !agentRunningPatterns.isEmpty()) {
            agentRunningPattern = agentRunningPatterns.get(0);
            Set<PatternAgent> newPatternAgents = new HashSet<>();

            t:
            for (AgentRunningPattern agentRunPattern : agentRunningPatterns) {
                if (patternSigs.contains(agentRunPattern.getPatternSig())) {
                    continue t;
                }
                List<PatternAgent> patAgents = agentRunPattern.getPatternAgents();
                for (PatternAgent patAgent : patAgents) {
                    if (agentIds.contains(patAgent.getAgentId())) {
                        patternSigs.add(agentRunPattern.getPatternSig());
                        newPatternAgents.addAll(patAgents);
                    }
                }
            }
            //set转换为list
            newPatternAgentList = new ArrayList<PatternAgent>(newPatternAgents);
        }

        newPatternAgentList.addAll(patternAgents);
        agentRunningPattern.setPatternAgents(newPatternAgentList);
        //7.2 储存新的运行样式
        agentRunningPattern.setTimelines(inputSimInfo.getTimelines());
        updateAgentPattern(agentRunningPattern);


        //8、为想定下对应的运行样式设置样式ID
        runPattern.setPatternSigRef(agentRunningPattern.getPatternSig());

        //8.1 添加当前实例到想定引用的样式中
        for (PatternAgent patternAgent : patternAgents) {
            PatternAgentUpdate update = new PatternAgentUpdate();
            update.setPatternAgentInstId(patternAgent.getAgentId());
            update.setPatternAgentAzimuth(patternAgent.getAzimuth());
            newPatternAgentUpdates.add(update);
        }
        runPattern.setPatternAgentUpdates(newPatternAgentUpdates);

        //9、添加新的运行样式到想定中
        newRunningPatterns.add(runPattern);

        //10、更新想定
        simulation.setRunningPatterns(newRunningPatterns);
        simulation = simulationService.saveSimulation(simulation);

        return simulation;
    }

    /**
     * 导入编队到想定
     *
     * @param inputSimInfo
     * @return
     */
    @Override
    public Simulation inputFormation(InputSimDto inputSimInfo) {
        //1、获取编队ID
        String formationSig = inputSimInfo.getFormationSig();

        //2、获取想定以及想定下的运行样式
        String simulationSig = inputSimInfo.getSimulationSig();
        Simulation simulation = mongoTemplate.findById(simulationSig, Simulation.class);
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        List<RunningPattern> newRunPats = new ArrayList<>(runningPatterns);  //想定中新的运行样式列表

        //3、获取编队信息
        Formation formation = formationService.getFormationById(formationSig);
        List<FormationMember> formationMembers = formation.getFormationMembers();

        //4、开始导入编队到想定中
        a:
        for (FormationMember member : formationMembers) {
            //4.1、获取实例Id
            String agentId = member.getAgentId();

            //4.2 判断实例是否已经在想定中，如果已经在则直接跳过创建，不创建新的
            for (RunningPattern runningPattern : runningPatterns) {
                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                    if (agentId.equals(patternAgentUpdate.getPatternAgentInstId())) {
                        continue a;
                    }
                }
            }

            //4.3 如果实例没有在想定中，则需要进行创建
            PatternAgent patternAgent = new PatternAgent();
            AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);
            Agent agent = agentService.getAgent(agentInstance.getAgentKey());


            //4.3.1 设置运行样式的wps
            PatternWayPoint patternWayPoint = inputSimInfo.getPatternWayPoint();
            List<PatternWayPoint> waypoints = patternAgent.getWaypoints();
            if (waypoints == null) {
                waypoints = new ArrayList<>();
            }
            if (patternWayPoint != null) {
                waypoints.add(patternWayPoint);
            } else {
                if (agent.getWaypoints() != null && !agent.getWaypoints().isEmpty()) {
                    PatternWayPoint waypoint = new PatternWayPoint();
                    waypoint.setWps(agent.getWaypoints().get(0).getWps());
                    waypoints.add(waypoint);
                }
            }

            //4.3.2 设置运行样式的装备分类码
            if (agent != null || agent.getAgentJetdsCodes() != null || agent.getAgentJetdsCodes().get(0) != null) {
                patternAgent.setAgentLabel(agent.getAgentJetdsCodes().get(0).getAgentJetdsCode());
            }

            //4.3.3 判断实例是否为子实例,如果为子实例则需要设置偏移量,并获取实例的父级实例Id列表
            List<String> pathList = new ArrayList<>();
            String asmParentPath = agentInstance.getAsmParentPath();
            if (asmParentPath.contains("/")) {
                AsmOffset asmOffset = new AsmOffset();

                //获取父级实例信息
                String[] path = asmParentPath.split("/");
                pathList = Arrays.asList(path);  //父级实例Id列表
                int index = pathList.indexOf(agentId);
                String pathIndex = pathList.get(index - 1);
                AgentInstance parentAgentInstance = agentInstanceService.getAgentInstById(pathIndex);
                Agent parentAgent = agentService.getAgent(parentAgentInstance.getAgentKey());
                List<SubAgent> subagents = parentAgent.getSubagents();

                //获取指定实例相对与父级Agent的偏移量
                for (SubAgent subAgent : subagents) {
                    if (agent.getAgentKey().equals(subAgent.getAgentChild())) {
                        List<ChildVolumeOffset> childVolumeOffsets = subAgent.getChildVolumeOffsets();
                        for (ChildVolumeOffset childVolumeOffset : childVolumeOffsets) {
                            if (agentInstance.getAgentOffsetKey().equals(childVolumeOffset.getOffsetKey())) {
                                BeanUtils.copyProperties(childVolumeOffset, asmOffset);
                            }
                        }
                    }
                }
                patternAgent.setAsmOffsets(asmOffset);
            }


            //4.3.4 设置样式其他参数
            BeanUtils.copyProperties(agentInstance, patternAgent);
            patternAgent.setWaypoints(waypoints);
//            patternAgent.setAsmParentPath(agentInstance.getAsmParentPath());
            patternAgent.setAgentKey(agent.getAgentKey());
            patternAgent.setAgentId(agentId);
//            patternAgent.setIffcode(agentInstance.getIffcode());
//            patternAgent.setInstanceName(agentInstance.getInstanceName());


            //5、获取该实例的组装关系下所有的实例Id,
            Set<String> agentIds = new HashSet<>();

            //5.1 获取子级实例Id列表
            List<AgentInstance> agentInstChild = agentInstanceService.getAgentInstByParentId(agentId);
            List<String> childIds = agentInstChild.stream()
                    .map(AgentInstance::getAgentId)
                    .collect(Collectors.toList());
            agentIds.addAll(pathList);
            agentIds.addAll(childIds);


            //6、将想定下该实例的组装关系的所有的运行样式整合为一个, 并添加当前实例到运行样式中（此处整合的是想定数据结构中样式的引用）
            RunningPattern runPattern = new RunningPattern(); //整合好的运行样式
            List<PatternAgentUpdate> newPatternAgentUpdates = runPattern.getPatternAgentUpdates();
            if (newPatternAgentUpdates == null) {
                newPatternAgentUpdates = new ArrayList<>();
            }
            List<String> patternIds = new ArrayList<>(); //需要整合的运行样式的Id列表
            p:
            for (RunningPattern runningPattern : runningPatterns) {
                if (patternIds.contains(runningPattern.getPatternSigRef())) {
                    continue p;
                }
                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                    if (agentIds.contains(patternAgentUpdate.getPatternAgentInstId())) {
                        patternIds.add(runningPattern.getPatternSigRef());
                        newPatternAgentUpdates.addAll(runningPattern.getPatternAgentUpdates());
                        int index = newRunPats.indexOf(runningPattern);
                        if (index >= 0) {
                            newRunPats.remove(runningPattern);
                        }
                    }
                }
            }


            //7、获取该实例组装关系的运行样式（一个组装关系对应一个运行样式）（此处整合的是运行样式库中的样式）
            Query query = new Query(Criteria.where("_id").in(patternIds));
            List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query, AgentRunningPattern.class);
            mongoTemplate.remove(query, AgentRunningPattern.class);

            //7.1 将想定下该实例的组装关系的所有的运行样式整合为一个
            AgentRunningPattern agentRunningPattern = new AgentRunningPattern();
            List<PatternAgent> newPatternAgentList = new ArrayList<>();

            List<String> patternSigs = new ArrayList<>();

            if (agentRunningPatterns != null && !agentRunningPatterns.isEmpty()) {
                agentRunningPattern = agentRunningPatterns.get(0);
                Set<PatternAgent> newPatternAgents = new HashSet<>();
                t:
                for (AgentRunningPattern agentRunPattern : agentRunningPatterns) {
                    if (patternSigs.contains(agentRunPattern.getPatternSig())) {
                        continue t;
                    }
                    List<PatternAgent> patternAgents = agentRunPattern.getPatternAgents();
                    for (PatternAgent patAgent : patternAgents) {
                        if (agentIds.contains(patAgent.getAgentId())) {
                            patternSigs.add(agentRunPattern.getPatternSig());
                            newPatternAgents.addAll(patternAgents);
                        }
                    }
                }

                //set转换为list
                newPatternAgentList = new ArrayList<PatternAgent>(newPatternAgents);
            }
            newPatternAgentList.add(patternAgent);
            agentRunningPattern.setPatternAgents(newPatternAgentList);

            //7.2 储存新的运行样式
            agentRunningPattern.setTimelines(inputSimInfo.getTimelines());

            updateAgentPattern(agentRunningPattern);


            //8、为想定下对应的运行样式设置样式ID
            runPattern.setPatternSigRef(agentRunningPattern.getPatternSig());

            //8.1 添加当前实例到想定引用的样式中
            PatternAgentUpdate update = new PatternAgentUpdate();
            update.setPatternAgentInstId(patternAgent.getAgentId());
            update.setPatternAgentAzimuth(patternAgent.getAzimuth());
            newPatternAgentUpdates.add(update);
            HashSet<PatternAgentUpdate> patternAgentUpdates = new HashSet<>(newPatternAgentUpdates);
            newPatternAgentUpdates = new ArrayList<>(patternAgentUpdates);

            runPattern.setPatternAgentUpdates(newPatternAgentUpdates);

            //9、添加新的运行样式到想定中
            newRunPats.add(runPattern);


            //10、将修改后的运行样式引用复制给之前的运行样式，为下一次循环做数据准备
            runningPatterns.clear();
            runningPatterns.addAll(newRunPats);
        }

        //11、添加想定
        simulation.setRunningPatterns(runningPatterns);
        List<Formation> formations = simulation.getFormations();
        if (formations == null) {
            formations = new ArrayList<>();
        }
        formations.add(formation);
        simulation.setFormations(formations);

        simulation = simulationService.saveSimulation(simulation);

        return simulation;

    }

    /**
     * 批量删除运行样式
     *
     * @param collect
     * @return
     */
    @Override
    public Long deleteBatchAgentRunningPattern(List<String> collect) {
        Query query = new Query(Criteria.where("_id").in(collect));
        return mongoTemplate.remove(query, AgentRunningPattern.class).getDeletedCount();
    }


    /**
     * 新建一个gaeactor并发送给gaeactor
     *
     * @param agentId
     * @return
     */
    @Override
    public ResponseResult createPatternSendGaeactor(String agentId, String gaeactorUrl, String simulationSig) {
        List<AgentInstance> agentInstances = agentInstanceService.getAgentInstByParentIdWithSelf(agentId);
        List<PatternAgent> patternAgents = new ArrayList<>();

        for (AgentInstance agentInstance : agentInstances) {
            //4.3 如果实例没有在想定中，则需要进行创建
            PatternAgent patternAgent = new PatternAgent();
            Agent agent = agentService.getAgent(agentInstance.getAgentKey());

            //4.3.1 设置运行样式的wps
            List<PatternWayPoint> waypoints = patternAgent.getWaypoints();
            if (waypoints == null) {
                waypoints = new ArrayList<>();
            }

            if (agent.getWaypoints() != null && !agent.getWaypoints().isEmpty()) {
                PatternWayPoint waypoint = new PatternWayPoint();
                waypoint.setWps(agent.getWaypoints().get(0).getWps());
                waypoints.add(waypoint);
            }


            //4.3.2 设置运行样式的装备分类码
            if (agent != null || agent.getAgentJetdsCodes() != null || agent.getAgentJetdsCodes().get(0) != null) {
                patternAgent.setAgentLabel(agent.getAgentJetdsCodes().get(0).getAgentJetdsCode());
            }

            //4.3.3 判断实例是否为子实例,如果为子实例则需要设置偏移量,并获取实例的父级实例Id列表
            String asmParentPath = agentInstance.getAsmParentPath();
            if (asmParentPath.contains("/")) {
                AsmOffset asmOffset = new AsmOffset();

                //获取父级实例信息
                String[] path = asmParentPath.split("/");
                int length = path.length;
                String pathIndex = path[length - 2];
                AgentInstance parentAgentInstance = agentInstanceService.getAgentInstById(pathIndex);
                Agent parentAgent = agentService.getAgent(parentAgentInstance.getAgentKey());
                List<SubAgent> subagents = parentAgent.getSubagents();

                //获取指定实例相对与父级Agent的偏移量
                for (SubAgent subAgent : subagents) {
                    if (agent.getAgentKey().equals(subAgent.getAgentChild())) {
                        List<ChildVolumeOffset> childVolumeOffsets = subAgent.getChildVolumeOffsets();
                        for (ChildVolumeOffset childVolumeOffset : childVolumeOffsets) {
                            if (agentInstance.getAgentOffsetKey().equals(childVolumeOffset.getOffsetKey())) {
                                BeanUtils.copyProperties(childVolumeOffset, asmOffset);
                            }
                        }

                    }
                }
                patternAgent.setAsmOffsets(asmOffset);
            }
            //4.3.4 设置样式其他参数
            BeanUtils.copyProperties(agentInstance, patternAgent);
            patternAgent.setWaypoints(waypoints);
            patternAgent.setAgentKey(agent.getAgentKey());
            patternAgent.setAgentId(agentInstance.getAgentId());
            patternAgents.add(patternAgent);
        }

        AgentRunningPattern agentRunningPattern = new AgentRunningPattern();

        agentRunningPattern.setPatternAgents(patternAgents);

        String responsUrl = null;
        Gson gson = new Gson();
        System.out.println(gson.toJson(agentRunningPattern));

        try {
            gaeactorUtil.runtimeData(agentRunningPattern, gaeactorUrl);
        } catch (Exception e) {
            return ResponseResult.error("false");
        }
        System.out.println(responsUrl);

        CommonUtil.tempRunPattern.put(simulationSig, agentRunningPattern);

        AgentPatternDto agentPatternVo = new AgentPatternDto();
        agentPatternVo.getAgentRuntimeIds().add(agentId);

        try {
            String response = gaeactorUtil.agentRuntimeQuery(agentPatternVo, gaeactorUrl);
        } catch (Exception e) {
            return ResponseResult.error(false);
        }

        return ResponseResult.success(agentPatternVo);

    }

    /**
     * 修改运行样式下的航路点
     * @param patternWayPointDto
     * @return
     */
    @Override
    public AgentRunningPattern updateWaypoint(PatternWayPointDto patternWayPointDto) {
        AgentRunningPattern agentPattern = mongoTemplate.findById(patternWayPointDto.getPatternSig(), AgentRunningPattern.class);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

        Optional<PatternAgent> first = patternAgents.stream()
                .filter(patternAgent -> patternAgent.getAgentId().equals(patternWayPointDto.getAgentId()))
                .findFirst();

        if (first.isPresent()) {
            PatternAgent patternAgent = first.get();
            List<PatternWayPoint> patternWayPoints = patternAgent.getWaypoints();

            // 修改 patternWayPoints 下的符合 id = patternWayPoint.getWpsKey 的为最新的
            patternWayPoints.stream()
                    .filter(point -> point.getWpsKey().equals(patternWayPointDto.getWpsKey()))
                    .forEach(point -> {
                        // 更新该点的属性
                        BeanUtils.copyProperties(patternWayPointDto, point);
                    });
        }


        agentPattern = mongoTemplate.save(agentPattern);
        return agentPattern;
    }

    /**
     * 修改运行样式下激活的航路
     * @param patternSig
     * @param agentId
     * @param wpsIndex
     * @return
     */
    @Override
    public AgentRunningPattern updateWpsActivate(String patternSig, String agentId, int wpsIndex) {
        AgentRunningPattern agentPattern = mongoTemplate.findById(patternSig, AgentRunningPattern.class);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

        Optional<PatternAgent> first = patternAgents.stream()
                .filter(patternAgent -> patternAgent.getAgentId().equals(agentId))
                .findFirst();

        if (first.isPresent()) {
            PatternAgent patternAgent = first.get();
            patternAgent.setWaypointsIndexActive(wpsIndex);
        }

        agentPattern = mongoTemplate.save(agentPattern);
        return agentPattern;
    }

    /**
     * 新增航路点
     * @param patternWayPointDto
     * @return
     */
    @Override
    public AgentRunningPattern saveWayPoint(PatternWayPointDto patternWayPointDto) {
        AgentRunningPattern agentPattern = mongoTemplate.findById(patternWayPointDto.getPatternSig(), AgentRunningPattern.class);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

        Optional<PatternAgent> first = patternAgents.stream()
                .filter(patternAgent -> patternAgent.getAgentId().equals(patternWayPointDto.getAgentId()))
                .findFirst();

        if (first.isPresent()) {
            PatternAgent patternAgent = first.get();
            List<PatternWayPoint> patternWayPoints = patternAgent.getWaypoints();

            PatternWayPoint pattern = new PatternWayPoint();
            BeanUtils.copyProperties(patternWayPointDto, pattern);

            patternWayPoints.add(pattern);
            patternAgent.setWaypointsIndexActive(patternWayPoints.size() - 1);
        }

        agentPattern = mongoTemplate.save(agentPattern);
        return agentPattern;
    }

    /**
     * 修改运行样式下的某一个实例
     * @param agentRunningPattern
     * @return
     */
    @Override
    public AgentRunningPattern updateInstInPattern(AgentRunningPattern agentRunningPattern) {
        AgentRunningPattern agentPattern = mongoTemplate.findById(agentRunningPattern.getPatternSig(), AgentRunningPattern.class);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();
        List<PatternAgent> newPatternAgents = agentRunningPattern.getPatternAgents();

        //替换patternAgent
        Iterator<PatternAgent> iterator = patternAgents.iterator();
        while (iterator.hasNext()) {
            PatternAgent next = iterator.next();
            for (PatternAgent newPatternAgent : newPatternAgents) {
                if (next.getAgentId().equals(newPatternAgent.getAgentId()))
                    iterator.remove();
                patternAgents.add(newPatternAgent);
                break;
            }
        }

        agentPattern.setPatternAgents(patternAgents);
        agentRunningPattern = mongoTemplate.save(agentPattern);
        return agentRunningPattern;
    }


    /**
     * 根据Agent修改运行样式下的路径信息（航路点除外）
     * @param agent
     */
    @Override
    public void syncWaypointsAndSave(Agent agent) {
        List<AgentWaypoint> agentWaypoints = agent.getWaypoints();
        if (agentWaypoints == null || agentWaypoints.isEmpty()) {
            return;
        }

        Map<String, AgentWaypoint> agentMap = agentWaypoints.stream()
                .collect(Collectors.toMap(AgentWaypoint::getWpsKey, Function.identity()));

        Query query = Query.query(Criteria.where("patternAgents.agentKey").is(agent.getAgentKey()));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query, AgentRunningPattern.class);

        agentRunningPatterns.forEach(pattern ->
                pattern.getPatternAgents().stream()
                        .filter(patternAgent -> patternAgent.getAgentKey().equals(agent.getAgentKey()))
                        .forEach(patternAgent -> {
                            if (patternAgent.getWaypoints() == null) {
                                patternAgent.setWaypoints(new ArrayList<>());
                            }
                            final List<PatternWayPoint> patternWps = patternAgent.getWaypoints();

                            // key -> 原有对象索引
                            Map<String, PatternWayPoint> patternWaypointMap = patternWps.stream()
                                    .collect(Collectors.toMap(PatternWayPoint::getWpsKey, Function.identity()));

                            // 1) 更新/新增
                            agentMap.forEach((key, agentWaypoint) -> {
                                PatternWayPoint pw = patternWaypointMap.computeIfAbsent(key, k -> {
                                    PatternWayPoint tmp = new PatternWayPoint();
                                    tmp.setWpsKey(k);
                                    tmp.setWps(agentWaypoint.getWps());
                                    patternWps.add(tmp);
                                    return tmp;
                                });
                                // 只复制非 wps 字段
                                BeanUtils.copyProperties(agentWaypoint, pw, "wps");
                            });

                            // 2) 删除多余
                            patternWps.removeIf(wp -> !agentMap.containsKey(wp.getWpsKey()));
                        })
        );

        // 保存回数据库
        agentRunningPatterns.forEach(mongoTemplate::save);
    }

    /**
     *
     * @param agentRunningPattern
     * @return
     */
    @Override
    public AgentRunningPattern updateAgentPattern(AgentRunningPattern agentRunningPattern) {
        return mongoTemplate.save(agentRunningPattern);
    }

    @Override
    public List<AgentRunningPattern> copyData(String userId,String simulationId) {
        LoginUser user = getCurrentUser(userId);
        Query query = new Query(Criteria.where("audit.createdById").is(userId));
        if(simulationId!=null && !simulationId.equals("")){
            query.addCriteria(Criteria.where("_id").is(simulationId));
        }

        List<Simulation> simulations = mongoTemplate.find(query, Simulation.class);


        List<String> agentRunningPatternIds = simulations.stream()
                .flatMap(simulation -> simulation.getRunningPatterns().stream())
                .map(RunningPattern::getPatternSigRef)
                .collect(Collectors.toList());


        Query query2 = new Query(Criteria.where("_id").in(agentRunningPatternIds));
        List<AgentRunningPattern> agentRunningPatterns = mongoTemplate.find(query2, AgentRunningPattern.class);

        for (AgentRunningPattern agentRunningPattern : agentRunningPatterns) {
            Audit audit = agentRunningPattern.getAudit();
            audit = AuditUtil.setCreateAudit(user, audit);
            agentRunningPattern.setAudit(audit);
        }

        return agentRunningPatterns;
    }


    /**
     * 更新运行样式速度
     * @param patternSig
     * @param agentId
     * @param speed
     * @return
     */
    @Override
    public AgentRunningPattern updateSpeed(String patternSig, String agentId, Double speed) {
        AgentRunningPattern agentPattern = mongoTemplate.findById(patternSig, AgentRunningPattern.class);
        List<PatternAgent> patternAgents = agentPattern.getPatternAgents();

        Optional<PatternAgent> first = patternAgents.stream()
                .filter(patternAgent -> patternAgent.getAgentId().equals(agentId))
                .findFirst();

        if (first.isPresent()) {
            PatternAgent patternAgent = first.get();
            patternAgent.setSpeed0(speed);
        }

        agentPattern = mongoTemplate.save(agentPattern);
        return agentPattern;
    }
}
