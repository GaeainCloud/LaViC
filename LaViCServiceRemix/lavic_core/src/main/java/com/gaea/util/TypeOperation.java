package com.gaea.util;

import com.gaea.agent.pojo.*;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.agentpattern.pojo.PatternAgent;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.doe.dto.VarPath;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentRunningPatternService;
import com.gaea.service.agent.AgentService;
import com.gaea.service.agent.SimulationService;
import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;

import java.lang.reflect.Field;
import java.util.ArrayList;
import java.util.List;

/**
 * 智能体参数选取类型：
 * 1. 实体的参数 AgentVar，初始为默认值, 实例覆盖实体后的参数，初始为默认值
 * 2. 实例POI点上绑定的参数AgentPOI，初始为默认值
 * 3. 动作中定义的参数AgentActionVar，初始为默认值
 * 4. 动力学计算输出的参数AgentOutput，跟动力学的初始条件和运行时有关
 * 5. 动力学的插件配置参数AgentDynInput
 * 6. 场域感知域的设置参数 AgentSmd
 * 7. 场域感知域的感知插件设置参数AgentSmdInput、通信插件设置参数
 * 8. 约束围栏参数 AgentFence
 * 9. 路径参数 AgentWpk, AgentWpkIndex
 * 10. 子级数量参数 SubAgentQty, SubAgentSelection
 * 注意，试验设计的空间都是数据空间，因而样本空间选入的各类参数都只能是整数或者浮点数，简化采样空间的步骤
 * 需要设计界面来从Agent中选择参数，并将选择的参数名称、路径记录下来
 */
public class TypeOperation {
    private AgentInstanceService agentInstanceService;
    private AgentService agentService;
    private SimulationService simulationService;
    private AgentRunningPatternService agentRunningPatternService;

    /**
     * Instantiates a new Type operation.
     *
     * @param agentInstanceService       the agent instance service
     * @param agentService               the agent service
     * @param simulationService          the simulation service
     * @param agentRunningPatternService the agent running pattern service
     */
    public TypeOperation(AgentInstanceService agentInstanceService, AgentService agentService, SimulationService simulationService, AgentRunningPatternService agentRunningPatternService) {
        this.agentInstanceService = agentInstanceService;
        this.agentService = agentService;
        this.simulationService = simulationService;
        this.agentRunningPatternService = agentRunningPatternService;
    }


    /**
     * 根据agentId查询Agent
     *
     * @param agentId the agent id
     * @return agent by agent id
     */
    public Agent getAgentByAgentId(String agentId) {
        AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);

        if (agentInstance == null) {
            return null;
        }
        //获取agentKey
        Agent agent = agentService.getAgent(agentInstance.getAgentKey());

        return agent;
    }


    /**
     * 根据agentId查询运行样式
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @return the pattern by agent id
     */
    public AgentRunningPattern getPatternByAgentId(String agentId, String simulationId) {
        Simulation simulation = simulationService.getSimulationById(simulationId);

        if (simulation == null) {
            return null;
        }

        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();
        for (RunningPattern runningPattern : runningPatterns) {
            List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
            for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                String patternAgentInstId = patternAgentUpdate.getPatternAgentInstId();

                if (patternAgentInstId.equals(agentId)) {
                    //获取运行样式id
                    String patternSigRef = runningPattern.getPatternSigRef();

                    AgentRunningPattern agentPattern = agentRunningPatternService.getAgentPattern(patternSigRef);

                    return agentPattern;
                }

            }
        }
        return null;
    }


    /**
     * 根据实例id和参数类型查询agent参数
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeAgentVar(String agentId) {
        Agent agent = getAgentByAgentId(agentId);

        if (agent != null) {
            //获取vardefs
            List<Variable> vardefs = agent.getVardefs();

            // 新集合用于存储提取的varDefault值作为路径的一部分

            List<VarPath> varPaths = new ArrayList<VarPath>();

            // 遍历vardefs列表，提取varDefault值并组装路径
            for (int i = 0; i < vardefs.size(); i++) {
                Variable variable = vardefs.get(i);
                List<String> varDefauls = variable.getVarDefault();
                String path = "/vardefs/" + i + "/varDefault";
                VarPath varPath = new VarPath(path, variable.getVarName(), variable.getVarName(), variable.getVarNameI18n());
                varPaths.add(varPath);
            }
            return varPaths;
        } else {
            return null;

        }
    }


    /**
     * 根据实例id和参数类型查询实体动作参数定义
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeAgentActionVar(String agentId) {
        Agent agent = getAgentByAgentId(agentId);

        if (agent != null) {
            //获取vardefs
            List<Action> axns = agent.getAxns();

            System.out.println(axns.size());

            List<VarPath> varPaths = new ArrayList<VarPath>();

            for (int i = 0; i < axns.size(); i++) {
                Action action = axns.get(i);
                List<Variable> vardefs = action.getVardefs();
                if (vardefs != null) {
                    for (int j = 0; j < vardefs.size(); j++) {
                        Variable variable = vardefs.get(j);
                        String path = "/axns/" + i + "/vardefs/" + j + "/varDefault";
                        VarPath varPath = new VarPath(path, action.getAxnName() + "_" + variable.getVarName(), action.getAxnName() + "_" + variable.getVarName(), action.getAxnNameI18n() + "_" + variable.getVarNameI18n());
                        varPaths.add(varPath);
                    }
                }
            }

            return varPaths;
        } else {
            return null;
        }
    }


    /**
     * 根据实例id和参数类型查询实体场域输入
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeAgentFieldInput(String agentId) {
        Agent agent = getAgentByAgentId(agentId);

        if (agent != null) {
            //获取vardefs
            List<Fldmd> fldmds = agent.getFldmds();

            List<VarPath> varPaths = new ArrayList<VarPath>();

            for (int i = 0; i < fldmds.size(); i++) {
                Fldmd fldmd = fldmds.get(i);

                String pathx = "/fldmds/" + i + "/offsetx";
                String pathy = "/fldmds/" + i + "/offsety";
                String pathz = "/fldmds/" + i + "/offsetz";
                VarPath varPathx = new VarPath(pathx, fldmd.getFldmdkwd(), fldmd.getFldmdName(), fldmd.getFldmdNameI18n());
                VarPath varPathy = new VarPath(pathy, fldmd.getFldmdkwd(), fldmd.getFldmdName(), fldmd.getFldmdNameI18n());
                VarPath varPathz = new VarPath(pathz, fldmd.getFldmdkwd(), fldmd.getFldmdName(), fldmd.getFldmdNameI18n());

                varPaths.add(varPathx);
                varPaths.add(varPathy);
                varPaths.add(varPathz);

            }
            return varPaths;
        } else {
            return null;
        }
    }


    /**
     * 根据实例id和参数类型查询实体感知域输入
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeAgentSmdInput(String agentId) {
        Agent agent = getAgentByAgentId(agentId);

        if (agent != null) {
            //获取vardefs
            List<Fldmd> fldmds = agent.getFldmds();

            List<VarPath> varPaths = new ArrayList<VarPath>();

            for (int i = 0; i < fldmds.size(); i++) {
                Fldmd fldmd = fldmds.get(i);
                List<Smd> smds = fldmd.getSmds();

                for (int j = 0; j < smds.size(); j++) {
                    Smd smd = smds.get(j);

                    String pathPitch = "/fldmds/" + i + "/smds/" + j + "/pitch";
                    String pathAzimuth = "/fldmds/" + i + "/smds/" + j + "/azimuth";
                    String pathDpch = "/fldmds/" + i + "/smds/" + j + "/dpch";
                    String pathDazm = "/fldmds/" + i + "/smds/" + j + "/dazm";
                    String pathRadius = "/fldmds/" + i + "/smds/" + j + "/radius";
                    String pathFrqdist = "/fldmds/" + i + "/smds/" + j + "/frqdist";

                    VarPath varPathPitch = new VarPath(pathPitch, fldmd.getFldmdkwd() + "_感知域俯仰角");
                    VarPath varPathAzimuth = new VarPath(pathAzimuth, fldmd.getFldmdkwd() + "_感知域方位角");
                    VarPath varPathDpch = new VarPath(pathDpch, fldmd.getFldmdkwd() + "_感知域某个场域俯仰张角");
                    VarPath varPathDazm = new VarPath(pathDazm, fldmd.getFldmdkwd() + "_某个场域方位张角");
                    VarPath varPathRadius = new VarPath(pathRadius, fldmd.getFldmdkwd() + "_感知域半径");
                    VarPath varPathFrqdist = new VarPath(pathFrqdist, fldmd.getFldmdkwd() + "_感知域频率均值");

                    varPaths.add(varPathPitch);
                    varPaths.add(varPathAzimuth);
                    varPaths.add(varPathDpch);
                    varPaths.add(varPathDazm);
                    varPaths.add(varPathRadius);
                    varPaths.add(varPathFrqdist);
                }

            }
            return varPaths;
        } else {
            return null;
        }
    }

    /**
     * 获取样式航点包
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @return list
     */
    public List<VarPath> executeAgentWpkIndex(String agentId, String simulationId) {
        AgentRunningPattern pattern = getPatternByAgentId(agentId, simulationId);

        if (pattern != null) {
            List<PatternAgent> patternAgents = pattern.getPatternAgents();

//            patternAgents = patternAgents.stream()
//                    .filter(patternAgent -> patternAgent.getAgentInstId().equals(agentId))
//                    .collect(Collectors.toList());

            // 新集合用于存储提取的varDefault值作为路径的一部分
            List<VarPath> varPaths = new ArrayList<VarPath>();

            for (int i = 0; i < patternAgents.size(); i++) {
                PatternAgent patternAgent = patternAgents.get(i);
                if (patternAgent.getAgentId().equals(agentId)) {
                    String path = "/patternAgents/" + i + "/waypointsIndexActive";
                    VarPath varPath = new VarPath(path, patternAgent.getAgentNote());
                    varPaths.add(varPath);
                }
            }

            return varPaths;
        } else {
            return null;
        }
    }


    /**
     * 获取样式基础设置
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @return list
     */
    public List<VarPath> executePatternBasicSettings(String agentId, String simulationId) {
        AgentRunningPattern pattern = getPatternByAgentId(agentId, simulationId);

        if (pattern != null) {
            List<PatternAgent> patternAgents = pattern.getPatternAgents();

            // 新集合用于存储提取的varDefault值作为路径的一部分
            List<VarPath> varPaths = new ArrayList<VarPath>();

            for (int i = 0; i < patternAgents.size(); i++) {
                PatternAgent patternAgent = patternAgents.get(i);

                String pathSpeed0 = "/patternAgents/" + i + "/speed0";
                String pathAzimuth = "/patternAgents/" + i + "/azimuth";
                String pathOffsetx0 = "/patternAgents/" + i + "/asmOffsets/offsetx0";
                String pathOffsety0 = "/patternAgents/" + i + "/asmOffsets/offsety0";
                String pathOffsetz0 = "/patternAgents/" + i + "/asmOffsets/offsetz0";
                String pathOffsetroll0 = "/patternAgents/" + i + "/asmOffsets/offsetroll0";
                String pathOffsetpitch0 = "/patternAgents/" + i + "/asmOffsets/offsetpitch0";
                String pathOffsetyaw0 = "/patternAgents/" + i + "/asmOffsets/offsetyaw0";

                VarPath varPathSpeed0 = new VarPath(pathSpeed0, patternAgent.getAgentNote() + "_速度");
                VarPath varPathAzimuth = new VarPath(pathAzimuth, patternAgent.getAgentNote() + "_方位角");
                VarPath varPathOffsetx0 = new VarPath(pathOffsetx0, patternAgent.getAgentNote() + "_x偏移");
                VarPath varPathOffsety0 = new VarPath(pathOffsety0, patternAgent.getAgentNote() + "_y偏移");
                VarPath varPathOffsetz0 = new VarPath(pathOffsetz0, patternAgent.getAgentNote() + "_z偏移");
                VarPath varPathOffsetroll0 = new VarPath(pathOffsetroll0, patternAgent.getAgentNote() + "_roll偏移");
                VarPath varPathOffsetpitch0 = new VarPath(pathOffsetpitch0, patternAgent.getAgentNote() + "_pitch偏移");
                VarPath varPathOffsetyaw0 = new VarPath(pathOffsetyaw0, patternAgent.getAgentNote() + "_yaw偏移");


                varPaths.add(varPathSpeed0);
                varPaths.add(varPathAzimuth);
                varPaths.add(varPathOffsetx0);
                varPaths.add(varPathOffsety0);
                varPaths.add(varPathOffsetz0);
                varPaths.add(varPathOffsetroll0);
                varPaths.add(varPathOffsetpitch0);
                varPaths.add(varPathOffsetyaw0);

                return varPaths;
            }


        }
        return null;
    }


    /**
     * 根据实例id和参数类型查询agent参数
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeOutPutAgentVar(String agentId) {
        Agent agent = getAgentByAgentId(agentId);

        if (agent != null) {
            //获取vardefs
            List<VarPool> varpools = agent.getVarpool();

            // 新集合用于存储提取的varDefault值作为路径的一部分

            List<VarPath> varPaths = new ArrayList<VarPath>();

            // 遍历vardefs列表，提取varDefault值并组装路径
            for (int i = 0; i < varpools.size(); i++) {
                VarPool varPool = varpools.get(i);

                String path = "/varPool/" + i + varPool.getVarSig();
                VarPath varPath = new VarPath(path, varPool.getVarSig());
                varPaths.add(varPath);
            }
            return varPaths;
        } else {
            return null;

        }
    }

    /**
     * Execute agent dyn input list.
     *
     * @param agentId the agent id
     * @return the list
     */
    public List<VarPath> executeAgentDynInput(String agentId) {
        AgentInstance agentInst = agentInstanceService.getAgentInstById(agentId);
        List<VarPath> varPaths = new ArrayList<VarPath>();

        try {
            //获取某个类下所有的字段
            Class<?> aClass = Class.forName("com.gaea.pojo.agent.agent.DynSetting");

            Field[] fields = aClass.getDeclaredFields();

            if (agentInst != null) {
                //获取实例下的动力学路径
                List<MissionableDynamic> missionableDynamics = agentInst.getMissionableDynamics();
                for (int i = 0; i < missionableDynamics.size(); i++) {
                    MissionableDynamic missionableDynamic = missionableDynamics.get(i);
                    String path = "/missionableDynamics/" + i + "/DynSetting";
                    DynSetting dynSettings = missionableDynamic.getDynSettings();
                    for (Field field : fields) {
                        field.setAccessible(true);
                        path += "/" + field.getName();
                        if(field!=null && field.get(dynSettings)!=null) {
                            VarPath varPath = new VarPath(path, field.get(dynSettings).toString());
                            varPaths.add(varPath);
                        }
                    }
                }

                List<FreelanceableDynamic> freelanceableDynamics = agentInst.getFreelanceableDynamics();
                for (int i = 0; i < freelanceableDynamics.size(); i++) {
                    FreelanceableDynamic freelanceableDynamic = freelanceableDynamics.get(i);
                    String path = "/freelanceableDynamics/" + i + "/DynSetting";
                    DynSetting dynSettings = freelanceableDynamic.getDynSettings();
                    for (Field field : fields) {
                        field.setAccessible(true);
                        path += "/" + field.getName();
                        VarPath varPath = new VarPath(path, field.get(dynSettings).toString());
                        varPaths.add(varPath);
                    }
                }


                List<NavigatableDynamic> navigatableDynamics = agentInst.getNavigatableDynamics();
                for (int i = 0; i < navigatableDynamics.size(); i++) {
                    NavigatableDynamic navigatableDynamic = navigatableDynamics.get(i);
                    String path = "/navigatableDynamics/" + i + "/DynSetting";
                    DynSetting dynSettings = navigatableDynamic.getDynSettings();
                    for (Field field : fields) {
                        field.setAccessible(true);
                        path += "/" + field.getName();
                        VarPath varPath = new VarPath(path, field.get(dynSettings).toString());
                        varPaths.add(varPath);
                    }
                }

                return varPaths;
            }
        } catch (ClassNotFoundException e) {
            throw new RuntimeException(e);
        } catch (IllegalAccessException e) {
            throw new RuntimeException(e);
        }
        return null;

    }
}
