package com.gaea.controller.agent;

import com.gaea.agent.dto.DoctrineDto;
import com.gaea.agent.dto.NeoDto;
import com.gaea.agent.pojo.Action;
import com.gaea.agent.pojo.Agent;
import com.gaea.agentinst.dto.AgentInstanceDto;
import com.gaea.agentinst.dto.InstanceInfo;
import com.gaea.agentinst.dto.InstanceOODA;
import com.gaea.agentinst.dto.PatternAction;
import com.gaea.agentinst.pojo.AgentInstance;
import com.gaea.agentinst.pojo.NeoRelation;
import com.gaea.agentpattern.pojo.AgentRunningPattern;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentRunningPatternService;
import com.gaea.service.agent.AgentService;
import com.gaea.service.agent.SimulationService;
import com.gaea.simulation.pojo.PatternAgentUpdate;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.VarPath;


import com.gaea.simulation.pojo.RunningPattern;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.util.neo4j.AgentNeo4jUtil;
import com.gaea.util.neo4j.Neo4jUtils;

import com.gaea.util.TypeOperation;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * @Description: 实例控制器：该类负责Agent实例化等操作
 * @Author: lrr
 * @Date: 2024 /1/19 17:16
 */
@RestController
@Controller("agentInst")
@Api(description = "装备实例管理：负责装备实例的创建、配置、运行状态管理等操作", tags = "装备实例管理")
public class AgentInstanceController {
    @Autowired
    private AgentInstanceService agentInstanceService;
    @Autowired
    private AgentService agentService;
    @Autowired
    private SimulationService simulationService;
    @Autowired
    private AgentNeo4jUtil neo4jUtils;
    @Autowired
    private AgentRunningPatternService agentRunningPatternService;


    /**
     * 修改实例下的条令
     * @param doctrineDto the doctrine dto
     * @return response result
     */
    @PostMapping("updateDoctrineFromInst")
    @ApiOperation(value = "修改实例下的条令", notes = "根据传入的条令对象更新指定实例的条令信息")
    public ResponseResult updateDoctrineFromInst(@RequestBody @ApiParam(value = "条令对象") DoctrineDto doctrineDto,
                                                 @RequestHeader("X-UserId") String userId) {
        boolean access = agentInstanceService.isAccess(doctrineDto.getAgentId(), userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前实例的权限");
        }
        AgentInstance instance = agentInstanceService.updateDoctrineFromInst(doctrineDto);
        return ResponseResult.success(instance);
    }


    /**
     * 实例化Agent,
     * 先设置实例的Agent最多为两级，
     * 后续需要改为多级
     * 即输入的Agentkey对应的子Agent下边还会有多级Agent
     * 需要一直查询到没有子Agent为止
     *
     * @param agentKey the agent key
     * @return response result
     */
    @PostMapping("saveInst")
    @ApiOperation(value = "添加实例", notes = "根据Agent的Key创建一个新的实例")
    public ResponseResult saveInst(@RequestParam @ApiParam(value = "Agent唯一标识") String agentKey,
                                   @RequestHeader("X-UserId") String userId) {
        InstanceInfo instanceInfo = agentInstanceService.saveAgentInstance(agentKey, userId);
        return ResponseResult.success(instanceInfo);
    }


    /**
     * 实例化Agent,
     * 先设置实例的Agent最多为两级，
     * 后续需要改为多级
     * 即输入的Agentkey对应的子Agent下边还会有多级Agent
     * 需要一直查询到没有子Agent为止
     *
     * @param agentKey the agent key
     * @return response result
     */
    @PostMapping("saveBatchInst")
    @ApiOperation(value = "批量添加实例", notes = "根据Agent的Key创建一个新的实例")
    public ResponseResult saveBatchInst(
            @RequestParam @ApiParam(value = "Agent唯一标识") String agentKey,
            @RequestParam @ApiParam(value = "需要创建的实例数量") int num,
            @RequestHeader("X-UserId") String userId) {
        InstanceInfo instanceInfo = agentInstanceService.saveBatchAgentInstance(agentKey,num, userId);
        return ResponseResult.success(instanceInfo);
    }


    /**
     * 修改实例
     *
     * @param agentInstance the agent instance
     * @return response result
     */
    @PostMapping("updateInst")
    @ApiOperation(value = "修改实例", notes = "更新指定实例的信息")
    public ResponseResult updateInst(@RequestBody @ApiParam(value = "实例对象") AgentInstance agentInstance,
                                     @RequestHeader("X-UserId") String userId) {
        boolean access = agentInstanceService.isAccess(agentInstance.getAgentId(), userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前实例的权限");
        }
        agentInstance = agentInstanceService.updateInst(agentInstance);
        return ResponseResult.success(agentInstance);
    }


    /**
     * 根据id查询实例
     *
     * @param agentId the agent id
     * @return instance by agent id
     */
    @GetMapping("/getInstanceByAgentId")
    @ApiOperation(value = "根据ID查询实例", notes = "根据Agent ID查询对应的实例信息")
    public ResponseResult getInstanceByAgentId(@RequestParam @ApiParam(value = "Agent ID") String agentId) {
        AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);
        return ResponseResult.success(agentInstance);
    }

    /**
     * 根据父级agentId查询实例
     *
     * @param agentParentId the agent parent id
     * @return agent inst by parent id
     */
    @GetMapping("/getAgentInstByParentId")
    @ApiOperation(value = "根据父级ID查询实例", notes = "根据父级Agent ID查询所有子实例")
    public ResponseResult getAgentInstByParentId(@RequestParam @ApiParam(value = "父级Agent ID") String agentParentId) {
        List<AgentInstance> agentInstances = agentInstanceService.getAgentInstByParentId(agentParentId);
        return ResponseResult.success(agentInstances);
    }


    /**
     * 根据agentId查询agentKey
     *
     * @param agentId the agent id
     * @return agent by agent id
     */
    @GetMapping("getAgentByAgentId")
    @ApiOperation(value = "根据实例ID查询Agent数据", notes = "根据实例ID查询对应的Agent基础数据")
    public ResponseResult getAgentByAgentId(@RequestParam @ApiParam(value = "实例ID") String agentId) {
        AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);

        if (agentInstance == null) {
            return ResponseResult.error("实例不存在");
        }
        //获取agentKey
        Agent agent = agentService.getAgent(agentInstance.getAgentKey());

        if (agent == null) {
            return ResponseResult.error("agent不存在");
        }

        return ResponseResult.success(agent);

    }


    /**
     * 分页查询所有实例
     *
     * @param pageNum       the page num
     * @param pageSize      the page size
     * @param campSig       the camp sig
     * @param agentInstName the agent inst name
     * @param userId        the user id
     * @return all instance
     */
    @GetMapping("getAllInstance")
    @ApiOperation(value = "分页查询所有实例", notes = "支持按阵营标识、实例名称等条件筛选")
    public ResponseResult getAllInstance(
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize,
            @RequestParam(required = false) @ApiParam("阵营标识") String campSig,
            @RequestParam(required = false) @ApiParam("实例名称") String agentInstName,
            @RequestParam(required = false) @ApiParam("用户名") String findUserId,
            @RequestParam(required = false) @ApiParam("装备类型") String agentType,
            @RequestHeader("X-UserId") String userId) {
        Page<AgentInstance> page = agentInstanceService.getAllInstance(pageNum, pageSize, campSig, userId, agentInstName, findUserId, agentType);

        return ResponseResult.success(page);
    }


    /**
     * 根据agentId查询运行样式
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @return pattern by agent id
     */
    @GetMapping("getPatternByAgentId")
    @ApiOperation(value = "查询实例运行样式", notes = "根据实例ID和想定ID查询对应的运行样式")
    public ResponseResult getPatternByAgentId(
            @RequestParam @ApiParam(value = "实例ID") String agentId,
            @RequestParam @ApiParam(value = "想定ID") String simulationId) {

        Simulation simulation = simulationService.getSimulationById(simulationId);

        if (simulation == null) {
            return ResponseResult.error("想定不存在");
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

                    return ResponseResult.success(agentPattern);
                }
            }
        }
        return ResponseResult.success("没有查到数据");
    }


    /**
     * 根据实例ID查询action
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @return action by agent id
     */
    @GetMapping("getActionByAgentId")
    @ApiOperation(value = "查询实例动作", notes = "根据实例ID和想定ID查询可执行的动作")
    public ResponseResult getActionByAgentId(
            @RequestParam @ApiParam(value = "实例ID") String agentId,
            @RequestParam @ApiParam(value = "想定ID") String simulationId
    ) {
        //创建返回值对象
        PatternAction patternAction = new PatternAction();
        //根据想定id查询想定
        Simulation simulation = simulationService.getSimulationById(simulationId);

        //获取想定下所有的运行样式
        List<RunningPattern> runningPatterns = simulation.getRunningPatterns();


        if (runningPatterns != null && runningPatterns.size() > 0) {
            for (RunningPattern runningPattern : runningPatterns) {
                String patternSigRef = runningPattern.getPatternSigRef();

                List<PatternAgentUpdate> patternAgentUpdates = runningPattern.getPatternAgentUpdates();
                for (PatternAgentUpdate patternAgentUpdate : patternAgentUpdates) {
                    if (patternAgentUpdate != null && patternAgentUpdate.getPatternAgentInstId() != null && patternAgentUpdate.getPatternAgentInstId().equals(agentId)) {
                        patternAction.setPatternId(patternSigRef);
                        break;
                    }
                }

            }
        }


        //根据agentId查询agentKey
        AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);

        Agent agent = agentService.getAgent(agentInstance.getAgentKey());

        if (agent == null) {
            return ResponseResult.error("没有找到agent");
        }

        List<Action> axns = agent.getAxns();
        patternAction.setAction(axns);

        if (axns == null || axns.size() == 0) {
            return ResponseResult.error("没有Action");
        }

        return ResponseResult.success(patternAction);
    }


    /**
     * *
     * 根据实例查Action
     *
     * @param agentId the agent id
     * @return action by id
     */
    @PostMapping("/getActionById")
    @ApiOperation(value = "根据实例ID查询动作", notes = "直接根据实例ID查询可执行的动作列表")
    public ResponseResult getActionById(@RequestParam @ApiParam(value = "实例ID") String agentId) {
        //根据agentId查询agentKey
        AgentInstance agentInstance = agentInstanceService.getAgentInstById(agentId);

        Agent agent = agentService.getAgent(agentInstance.getAgentKey());

        if (agent == null) {
            return ResponseResult.error("没有找到agent");
        }

        List<Action> axns = agent.getAxns();
        if (axns == null || axns.size() == 0) {
            return ResponseResult.error("没有Action");
        }

        return ResponseResult.success(axns);
    }


    /**
     * 获取节点关系
     *
     * @return agent instance tree
     */
    @GetMapping("/getAgentInstanceTree")
    @ApiOperation(value = "获取实例建制树", notes = "获取所有实例之间的层级关系")
    public ResponseResult getAgentInstanceTree() {
        List<AgentInstanceDto> allChildren = AgentNeo4jUtil.getAllChildren();
        return ResponseResult.success(allChildren);
    }

    /**
     * 获取所有实例节点
     *
     * @return inst node
     */
    @GetMapping("/getInstNode")
    @ApiOperation(value = "获取所有实例节点", notes = "获取所有实例节点及其关系信息")
    public ResponseResult getInstNode() {
        List<AgentInstanceDto> allNode = Neo4jUtils.getAllNode();
        List<NeoRelation> allNodeWithRelationship = Neo4jUtils.getAllNodeWithRelationship();

        NeoDto neoDto = new NeoDto();
        neoDto.setInstances(allNode);
        neoDto.setRelations(allNodeWithRelationship);
        return ResponseResult.success(neoDto);
    }

    /**
     * 根据Id删除实例
     *
     * @param instId the inst id
     * @return response result
     */
    @PostMapping("deleteInstanceById")
    @ApiOperation(value = "删除指定实例", notes = "根据实例ID删除对应的实例及其关联数据")
    public ResponseResult deleteInstanceById(@RequestParam @ApiParam(value = "实例ID") String instId,
                                             @RequestHeader("X-UserId") String userId) {
        boolean access = agentInstanceService.isAccess(instId, userId);
        if (!access) {
            return ResponseResult.none("您没有操作当前实例的权限");
        }
        Long flag = agentInstanceService.deleteInstanceById(instId);
        neo4jUtils.removeOneNode(instId);
        return ResponseResult.success("共计删除" + flag + "个实例");
    }

    /**
     * 清空所有实例
     *
     * @return response result
     */
    @PostMapping("deleteInstance")
    @ApiOperation(value = "清空所有实例", notes = "删除系统中所有的实例数据")
    public ResponseResult deleteInstance() {
        Long flag = agentInstanceService.deleteAllInst();
        Neo4jUtils.removeAllNode();
        return ResponseResult.success("共计删除" + flag + "个实例");
    }


    /**
     * 根据输入参数的类型获取输入参数的参数路径信息
     *
     * @param agentId      the agent id
     * @param simulationId the simulation id
     * @param varType      the var type
     * @return input var
     */
    @GetMapping("getInputVar")
    @ApiOperation(value = "获取输入参数路径", notes = "根据实例ID、想定ID和变量类型获取输入参数的路径信息")
    public ResponseResult getInputVar(
            @RequestParam @ApiParam(value = "实例ID") String agentId,
            @RequestParam @ApiParam(value = "想定ID") String simulationId,
            @RequestParam @ApiParam(value = "变量类型") String varType) {

        List<VarPath> varPaths = agentInstanceService.getInputVar(agentId, simulationId, varType);

        return ResponseResult.success(varPaths);
    }


    /**
     * 根据输入参数的类型获取输出参数的参数路径信息
     *
     * @param agentId      the agent id
     * @param varType      the var type
     * @return output var
     */
    @GetMapping("getOutputVar")
    @ApiOperation(value = "获取输出参数路径", notes = "根据实例ID、想定ID和变量类型获取输出参数的路径信息")
    public ResponseResult getOutputVar(
            @RequestParam @ApiParam(value = "实例ID") String agentId,
            @RequestParam @ApiParam(value = "变量类型") String varType) {

        TypeOperation operation = new TypeOperation(agentInstanceService, agentService, simulationService, agentRunningPatternService);
        List<VarPath> varPaths = null;
        switch (varType) {
            case "AgentVar":
                varPaths = operation.executeOutPutAgentVar(agentId);
                break;
            case "AgentDynOutput":
                break;
            case "AgentFieldOutput":
                varPaths = operation.executeAgentFieldInput(agentId);
                break;
            case "AgentSmdOutput":
                varPaths = operation.executeAgentSmdInput(agentId);
                break;
            default:
                return ResponseResult.error("没有找到对应的类型");
        }

        return ResponseResult.success(varPaths);


    }


    /**
     * 根据父级实例Id查询子级实例树
     *
     * @param parentId the parent id
     * @return child inst
     */
    @GetMapping("/getChildInst")
    @ApiOperation(value = "查询子级实例树", notes = "根据父级实例ID查询所有子级实例的树形结构")
    public ResponseResult getChildInst(@RequestParam @ApiParam(value = "父级实例ID") String parentId) {
        List<AgentInstance> agentInst = agentInstanceService.getAgentInstByParentId(parentId);
        return ResponseResult.success(agentInst);
    }


    /**
     * 查询实例与实例之间的ooda环
     *
     * @param instId1 the inst id 1
     * @param instId2 the inst id 2
     * @return inst ooda
     */
    @GetMapping("/getInstOoda")
    @ApiOperation(value = "查询实例间OODA环", notes = "查询两个实例之间的OODA环关系")
    public ResponseResult getInstOoda(@RequestParam @ApiParam(value = "实例ID1") String instId1,
                                      @RequestParam @ApiParam(value = "实例ID2") String instId2) {
        InstanceOODA instanceOODA = agentInstanceService.getInstOoda(instId1, instId2);
        return ResponseResult.success(instanceOODA);
    }


    /**
     * 查询Agent与Agent之间的ooda环
     *
     * @param agentKey1 the agent key 1
     * @param agentKey2 the agent key 2
     * @return agent ooda
     */
    @GetMapping("/getAgentOoda")
    @ApiOperation(value = "查询Agent间OODA环", notes = "查询两个Agent之间的OODA环关系")
    public ResponseResult getAgentOoda(@RequestParam @ApiParam(value = "Agent Key1") String agentKey1,
                                       @RequestParam @ApiParam(value = "Agent Key2") String agentKey2) {
        InstanceOODA instanceOODA = agentInstanceService.getAgentOoda(agentKey1, agentKey2);
        return ResponseResult.success(instanceOODA);
    }

}
