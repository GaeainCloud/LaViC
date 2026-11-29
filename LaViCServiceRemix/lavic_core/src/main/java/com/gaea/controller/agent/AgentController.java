package com.gaea.controller.agent;

import com.fasterxml.jackson.databind.ObjectMapper;

import com.gaea.agent.dto.*;
import com.gaea.agent.pojo.*;
import com.gaea.agent.pojo.AgentVo;
import com.gaea.check.pojo.AgentError;
import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.cmo.util.ZipUtil;
import com.gaea.doe.gaeactor.AgentListDto;
import com.gaea.eval.dto.EvalIndexDto;
import com.gaea.model.dto.AgentModel;
import com.gaea.model.dto.Progress;
import com.gaea.model.pojo.Model;
import com.gaea.model.pojo.ModelUrl;
import com.gaea.service.agent.AgentInstanceService;
import com.gaea.service.agent.AgentRunningPatternService;
import com.gaea.service.agent.AgentService;
import com.gaea.simulation.pojo.Simulation;
import com.gaea.user.pojo.TenantAgent;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.apache.poi.ss.formula.functions.Na;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.BeanUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import javax.servlet.http.HttpServletResponse;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.util.*;
import java.util.concurrent.Callable;
import java.util.concurrent.Future;
import java.util.stream.Collectors;


/**
 * @Description: 仿真模型控制器：该类负责仿真模型的各种操作以及仿真模型内的各种配置
 * @Author: lrr
 * @Date: 2023 /8/16 10:10
 */
@RestController
@Controller("agent")
@Api(description = "仿真模型管理", tags = "仿真模型管理")
public class AgentController {
    private static final Logger log = LoggerFactory.getLogger(AgentController.class);

    @Autowired
    private AgentService agentService;
    @Autowired
    private AgentRunningPatternService agentRunningPatternService;



    /*****************************************Agent的增删改查*************************************/

    /**
     * 测试接口
     * 做数据修复接口
     * 添加租户与Agent关系
     *
     * @param tenantId 租户ID
     * @return ResponseResult 空
     */
    @PostMapping("addTenantAgent")
    @ApiOperation(value = "添加租户关联", notes = "建立租户和仿真模型之间的关联关系")
    public ResponseResult addTenantAgent(@RequestParam String tenantId) {
        agentService.tempGetAllAgent(tenantId);
        return ResponseResult.success("");
    }


    /**
     * 测试接口
     * 做数据修复接口
     * 添加租户与Agent关系
     *
     * @return ResponseResult 空
     */
    @PostMapping("deleteTenantAgent")
    @ApiOperation(value = "删除租户关联", notes = "删除租户和仿真模型之间的关联关系")
    public ResponseResult deleteTenantAgent() {
        agentService.tempdeleteTenantAgent();
        return ResponseResult.success("");
    }




    /**
     * 判断AgentName是否重名
     * 同租户下Agent不能重名
     *
     * @param agentName 租户ID
     * @return ResponseResult 空
     */
    @PostMapping("isNameExist")
    @ApiOperation(value = "判断仿真模型名称是否已存在", notes = "判断仿真模型名称是否已存在")
    public ResponseResult isNameExist(
            @RequestParam @ApiParam("AgentName") String agentName,
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestHeader("X-UserId") String userId
    ) {
        boolean flag= agentService.isNameExist(userId, agentName,agentKey);
        if(!flag){
            return ResponseResult.warn("名称已存在");
        }else {
            return ResponseResult.success("");
        }
    }




    /**
     * 获取已经删除的Agent列表
     *
     * @param userId 用户ID
     * @return ResponseResult 该用户创建的并且已经被删除的Agent列表
     */
    @GetMapping("getDeletedAgent")
    @ApiOperation(value = "查询已删除模型", notes = "获取所有已被标记为删除的仿真模型")
    public ResponseResult getDeletedAgent(@RequestHeader("X-UserId") String userId) {
        List<Agent> agents = agentService.getDeleteAgent(userId);
        return ResponseResult.success(agents);
    }


    /**
     * 清理已经删除的Agent列表
     * 注意：此操作不可逆,删除掉的Agent将无法恢复
     *
     * @param agentKeys Agent的唯一值 agentKey列表
     * @return ResponseResult 删除的Agent的数量
     */
    @PostMapping("clearAgent")
    @ApiOperation(value = "清理模型数据", notes = "彻底删除指定的仿真模型数据")
    public ResponseResult clearAgent(@RequestBody @ApiParam(value = "模型Key列表") List<String> agentKeys) {
        Long count = agentService.clear(agentKeys);
        return ResponseResult.success(count);
    }


    /**
     * 判断Agent是否重复
     *
     * @param file   需要导入的Agent json文件
     * @param userId 当前登录的用户Id
     * @return ResponseResult 文件是否重复/文件是否解析成功
     */
    @PostMapping("isAgentExist")
    @ApiOperation(value = "检查模型存在", notes = "检查要导入的仿真模型是否已存在")
    public ResponseResult isAgentExist(@RequestBody @ApiParam(value = "模型配置文件") MultipartFile file,
                                       @RequestHeader("X-UserId") String userId) {
        try {
            ResponseResult result = agentService.isAgentExist(file, userId);

            return result;
        } catch (IOException e) {
            log.error("Failed to check agent existence, userId={}", userId, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "导入出现未知错误", e);
        }
    }

    /**
     * 导入Agent列表
     *
     * @param file   Agent列表的json文件
     * @param userId token中解析的用户Id，用户id不需要单独传，会从token中解析
     * @return ResponseResult 导入的Agent列表/导入失败的提示
     */
    @PostMapping("inputAgent")
    @ApiOperation(value = "导入模型", notes = "从配置文件导入仿真模型数据")
    public ResponseResult inputAgent(@RequestBody @ApiParam(value = "模型配置文件") MultipartFile file,
                                     @RequestHeader("X-UserId") String userId) {

        // 检查上传的文件是否为空
        if (file.isEmpty()) {
            return ResponseResult.notFound("上传的文件为空！");
        }

        try {
            return  agentService.inputAgent(file, userId);
        } catch (IOException e) {
            log.error("Failed to import agent, userId={}", userId, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "导入Agent后台发生异常", e);
        }
    }

    /**
     * 导入Agent列表
     *
     * @param file   Agent列表的json文件
     * @param userId token中解析的用户Id，用户id不需要单独传，会从token中解析
     * @return ResponseResult 导入的Agent列表/导入失败的提示
     */
    @PostMapping("inputAndCreateAgent")
    @ApiOperation(value = "导入并创建Agent", notes = "导入并创建新的Agent")
    public ResponseResult inputAndCreateAgent(@RequestBody @ApiParam(value = "Agent配置文件") MultipartFile file,
                                              @RequestHeader("X-UserId") String userId) {
        // 检查上传的文件是否为空
        if (file.isEmpty()) {
            return ResponseResult.notFound("上传的文件为空！");
        }
        try {
            List<Agent> agents = agentService.inputAndCreateAgent(file, userId);
            return ResponseResult.success(agents);
        } catch (IOException e) {
            log.error("Failed to import and create agent, userId={}", userId, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "导入Agent后台发生异常", e);
        }
    }


    /**
     * 导出agent数据
     *
     * @param agentKeys Agent的唯一值 agentKey列表
     * @return ResponseEntity  Agent列表的json文件
     */
    @PostMapping("exportAgent")
    @ApiOperation(value = "导出模型", notes = "将指定的仿真模型数据导出为配置文件")
    public ResponseEntity exportAgent(@RequestParam @ApiParam(value = "模型Key列表") List<String> agentKeys) {
        ResponseEntity result = agentService.exportAgent(agentKeys);
        return result;
    }


    /**
     * 添加Agent
     *
     * @param agent    需要新增的Agent数据
     * @param isGitLab 是否创建当前新增的Agent数据的gitLab仓库
     * @param userId   当前登录的用户
     * @return ResponseResult 新增成功/不成功以及原因
     */
    @ApiOperation("创建模型")
    @PostMapping("/saveAgent")
    public ResponseResult saveAgent(@RequestBody @ApiParam("模型对象") Agent agent,
                                    @RequestParam @ApiParam("是否创建Git仓库") boolean isGitLab,
                                    @RequestHeader("X-UserId") String userId) {
        String message = agentService.saveAgent(agent, isGitLab, userId);
        if (message.equals(agent.getAgentKey())) {
            return ResponseResult.success(message);
        } else {
            return ResponseResult.none(message);
        }
    }

    /**
     * 复制Agent
     *
     * @param agentKey Agent的唯一值
     * @param isGitLab 是否创建当前新增的Agent数据的gitLab仓库
     * @param userId   当前登录的用户
     * @return ResponseResult 复制成功/不成功以及原因
     */
    @ApiOperation("复制模型")
    @PostMapping("/copyAgent")
    public ResponseResult copyAgent(
            @RequestParam @ApiParam("源模型Key") String agentKey,
            @RequestParam @ApiParam("是否创建Git仓库") boolean isGitLab,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.copyAgent(agentKey, userId, isGitLab);
        if (agent != null) {
            return ResponseResult.success(agent);
        } else {
            return ResponseResult.none("动力学下的插件有非json情况");
        }
    }


    /**
     * 查询所有Agent
     *
     * @param campSig  阵营的唯一值，目的为了查询于当前用户所在阵营一直的Agent数，限制当前登录的用户不能查看其他阵营下的Agent
     * @param agentKwd Agent关键字，如果该参数有值，则根据关键字进行模糊查询
     * @param pageNum  分页查询中的当前页，默认为1
     * @param pageSize 煤业显示的条数，默认为10
     * @param userId   当前登录的用户Id
     * @return ResponseResult 查到的于当前用户同阵营下以及模糊查询到的最终的指定页数的Agent列表，位于Data下
     */
    @GetMapping("getAllAgent")
    @ApiOperation(value = "查询模型列表", notes = "分页查询仿真模型列表，支持多种筛选条件")
    public ResponseResult getAllAgent(
            @RequestParam(required = false) @ApiParam("阵营标识") String campSig,
            @RequestParam(required = false) @ApiParam("模型关键字") String agentKwd,
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize,
            @RequestParam(required = false) @ApiParam("用户名") String findUserId,
            @RequestParam(required = false,defaultValue = "0") @ApiParam("模型类型") Integer agentTag,
            @RequestParam(required = false) @ApiParam("模型类型") String businessType,
            @RequestHeader("X-UserId") String userId) {

        Page<Agent> allAgent = agentService.getAllAgent(campSig, agentKwd, pageNum, pageSize, userId, findUserId,agentTag,businessType);

        return ResponseResult.success(allAgent);
    }


    /**
     * 查询所有AgentName和AgentKey
     */
    @GetMapping("getAllAgentName")
    @ApiOperation(value = "查询所有AgentName和AgentKey", notes = "查询所有AgentName和AgentKey")
    public ResponseResult getAllAgentName() {

        Map<String,List<TenantAgent>> allAgent = agentService.getAllAgentName();

        return ResponseResult.success(allAgent);
    }


    /**
     * 修改Agent
     *
     * @param agent  the agent
     * @param userId the user id
     * @return response result
     */
    @PostMapping("updateAgent")
    @ApiOperation(value = "更新模型", notes = "修改现有仿真模型的信息")
    public ResponseResult updateAgent(@RequestBody @ApiParam("模型对象") Agent agent,
                                      @RequestHeader("X-UserId") String userId) {
        //判断用户是否有修改指定Agent的权限
        boolean flag = agentService.isAccess(agent, userId);
        if (!flag) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        //判断
        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        String agentKey = agent.getAgentKey();

        List<Fldmd> fldmds = agent.getFldmds();

        //感知域绑定场域id
        for (Fldmd fldmd : fldmds) {
            List<Smd> smds = fldmd.getSmds();
            String fldmdkey = fldmd.getFldmdkey();
            if (smds != null) {
                for (Smd smd : smds) {
                    smd.setFldid(fldmdkey);
                }
                fldmd.setSmds(smds);
            }
        }

        //varpool赋值
        List<Variable> vardefs = agent.getVardefs();
        ArrayList varpool = new ArrayList();
        for (Variable vardef : vardefs) {
            VarPool pool = new VarPool(vardef.getVarSig(), vardef.getVarDefault());
            varpool.add(pool);
        }

        agent.setVarpool(varpool);

        agent.setFldmds(fldmds);
        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }
        agent = agentService.updateAgent(agent, userId);



        if (agent != null) {
            return ResponseResult.success(agent.getAgentKey());
        } else {
            return ResponseResult.none("动力学下的插件有非json情况");
        }
    }


    /**
     * 修改Agent
     *
     * @param agentVo  the agent
     * @param userId the user id
     * @return response result
     */
    @PostMapping("updateAgentDesc")
    @ApiOperation(value = "更新模型详情", notes = "修改现有仿真模型的详情")
    public ResponseResult updateAgentDesc(@RequestBody @ApiParam("模型对象") AgentVo agentVo,
                                      @RequestHeader("X-UserId") String userId) {
        //判断用户是否有修改指定Agent的权限
        Agent agent = agentService.getAgent(agentVo.getAgentKey());
        boolean flag = agentService.isAccess(agent, userId);
        if (!flag) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        BeanUtils.copyProperties(agentVo, agent);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        //判断
        agent = agentService.updateAgent(agent, userId);
        if (agent != null) {
            return ResponseResult.success(agent.getAgentKey());
        } else {
            return ResponseResult.none("动力学下的插件有非json情况");
        }
    }


    /**
     * 修改Agent顺序
     *
     * @return response result
     */
    @PostMapping("updateAgentOrder")
    @ApiOperation(value = "更新模型顺序", notes = "修改仿真模型的显示顺序")
    public ResponseResult updateAgentOrder(@RequestParam @ApiParam("模型Key") String agentKey,
                                           @RequestParam @ApiParam("新顺序值") long order) {
        Agent agent = agentService.getAgent(agentKey);
        if (agent != null) {
            agent.setOrder(order);
            agentService.updateAgent(agent, null);
            return ResponseResult.success("修改成功");
        } else {
            return ResponseResult.error("Agent不存在");
        }
    }


    /**
     * 根据id查询Agent
     *
     * @param id the id
     * @return agent by id
     */
    @GetMapping("getAgentById")
    @ApiOperation(value = "查询模型详情", notes = "根据ID查询仿真模型的详细信息")
    public ResponseResult getAgentById(@RequestParam @ApiParam("模型ID") String id) {
        Agent agent = agentService.getAgent(id);
        if (agent != null) {
            return ResponseResult.success(agent);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }

    /**
     * 查询模型介绍详情
     *
     * @param id the id
     * @return agent by id
     */
    @GetMapping("getAgentDescById")
    @ApiOperation(value = "查询模型介绍详情", notes = "查询模型介绍详情")
    public ResponseResult getAgentDescById(@RequestParam @ApiParam("模型ID") String id) {
        AgentVo agent = agentService.getAgentDescById(id);
        if (agent != null) {
            return ResponseResult.success(agent);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }


    /**
     * 根据id查询Agent
     *
     * @param agentKeys the agent keys
     * @return response result
     */
    @GetMapping("checkAgent")
    @ApiOperation(value = "校验模型", notes = "检查指定仿真模型的有效性")
    public ResponseResult checkAgent(@RequestParam @ApiParam("模型Key列表") List<String> agentKeys) {
        AgentError error = agentService.checkAgent(agentKeys);
        return ResponseResult.success(error);
    }

    /**
     * 修正Agent
     *
     * @param agentError the agent error
     * @return response result
     */
    @PostMapping("fixAgent")
    @ApiOperation(value = "修复模型", notes = "修正仿真模型中的错误数据")
    public ResponseResult fixAgent(@RequestBody @ApiParam("错误信息对象") AgentError agentError) {
        Agent agent = agentService.fixAgent(agentError);
        return ResponseResult.success(agent);
    }


    /**
     * 删除Agent 假删除
     *
     * @param id the id
     * @return response result
     */
    @PostMapping("deleteAgent")
    @ApiOperation(value = "删除模型", notes = "删除指定的仿真模型")
    public ResponseResult deleteAgent(@RequestHeader("X-UserId") String userId,
                                      @RequestParam @ApiParam("模型ID") String id) {
        Agent agent = agentService.getAgent(id);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        Boolean flag = agentService.deleteAgent(id, userId);
        if (flag) {
            return ResponseResult.success("删除成功");
        } else {
            return ResponseResult.error("删除失败,只能删除自己创建的Agent!");
        }
    }


    /**
     * 根据Agent运行样式id查询Agent数据
     * 并把数据传给Gaeactor*
     *
     * @param agentPatternId 运行样式ID
     * @param gaeactorUrl    gaeactor连接地址
     * @return agent by agent pattern id
     */
    @ApiOperation("发送模型数据")
    @GetMapping("sendAgentToGaeactor")
    public ResponseResult sendAgentToGaeactor(
            @RequestParam @ApiParam("运行样式ID") String agentPatternId,
            @RequestParam @ApiParam("执行器URL") String gaeactorUrl) {
        try {
            AgentListDto agentList = agentService.sendAgentToGaeactor(agentPatternId, gaeactorUrl);
            return ResponseResult.success(agentList);
        } catch (Exception e) {
            log.error("Failed to send agent to gaeactor, agentPatternId={}, gaeactorUrl={}", agentPatternId, gaeactorUrl, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "连接gaeactor失败", e);
        }
    }


    /**
     * 发送新的agent到gaeactor
     *
     * @param agentId
     * @param gaeactorUrl
     * @return
     */
    @PostMapping("sendNewAgentToGaeactor")
    @ApiOperation("发送新的agent到gaeactor")
    public ResponseResult sendNewAgentToGaeactor(@RequestParam @ApiParam("Agent实例id") String agentId, @RequestParam @ApiParam("gaeactor路径") String gaeactorUrl) {
        try {
            AgentListDto agentList = agentService.sendNewAgentToGaeactor(agentId, gaeactorUrl);
            return ResponseResult.success(agentList);
        } catch (Exception e) {
            log.error("Failed to send new agent to gaeactor, agentId={}, gaeactorUrl={}", agentId, gaeactorUrl, e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "连接gaeactor失败", e);
        }
    }


    /******************************************动力学的增删改查*********************************************************/

    /**
     * 添加动力学
     *
     * @return response result
     */
    @PostMapping("saveDynamic")
    @ApiOperation(value = "添加动力学", notes = "添加动力学")
    public ResponseResult saveDynamic(
            @RequestHeader("X-UserId") String userId,
            @RequestBody @ApiParam("动力学信息") DynamicDto dynamicDto
    ) {
        Agent agent = agentService.getAgent(dynamicDto.getAgentKey());
        //判断用户是否有修改指定Agent的权限
        boolean flag = agentService.isAccess(agent, userId);
        if (!flag) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        if (agent == null) {
            return ResponseResult.warn("agent为空，请检查agentKey");
        }

        String dynType = dynamicDto.getDynType();


        switch (dynType) {
            case "locatable":
                List<Object> locatableDynamics = agent.getLocatableDynamics();
                return ResponseResult.success(locatableDynamics);

            case "freelanceable":
                List<FreelanceableDynamic> freelanceableDynamics = agent.getFreelanceableDynamics();
                FreelanceableDynamic freelanceableDynamic = new FreelanceableDynamic();
                BeanUtils.copyProperties(dynamicDto, freelanceableDynamic);
                freelanceableDynamics.add(freelanceableDynamic);
                agent.setFreelanceableDynamics(freelanceableDynamics);
                agentService.updateAgent(agent, userId);
                return ResponseResult.success(freelanceableDynamics);
            case "navigatable":
                List<NavigatableDynamic> navigatableDynamics = agent.getNavigatableDynamics();
                NavigatableDynamic navigatableDynamic = new NavigatableDynamic();
                BeanUtils.copyProperties(dynamicDto, navigatableDynamic);
                navigatableDynamics.add(navigatableDynamic);
                agent.setNavigatableDynamics(navigatableDynamics);
                agentService.updateAgent(agent, userId);
                return ResponseResult.success(navigatableDynamics);

            case "missionable":
                List<MissionableDynamic> missionableDynamics = agent.getMissionableDynamics();
                MissionableDynamic missionableDynamic = new MissionableDynamic();
                BeanUtils.copyProperties(dynamicDto, missionableDynamic);
                missionableDynamics.add(missionableDynamic);
                agent.setMissionableDynamics(missionableDynamics);
                agentService.updateAgent(agent, userId);
                return ResponseResult.success(missionableDynamics);

        }
        return ResponseResult.warn("未知的动力学类型");
    }


    /**
     * 查询动力学
     *
     * @return response result
     */
    @GetMapping("getDynamicByType")
    @ApiOperation(value = "查询动力学", notes = "查询动力学")
    public ResponseResult getDynamicByType(
            @RequestParam @ApiParam("模型Key") String agentKey,
            @RequestParam @ApiParam("动力学类型") String dynType
    ) {

        Agent agent = agentService.getAgent(agentKey);

        switch (dynType) {
            case "locatable":
                List<Object> locatableDynamics = agent.getLocatableDynamics();
                return ResponseResult.success(locatableDynamics);

            case "freelanceable":
                List<FreelanceableDynamic> freelanceableDynamics = agent.getFreelanceableDynamics();
                return ResponseResult.success(freelanceableDynamics);

            case "navigatable":
                List<NavigatableDynamic> navigatableDynamics = agent.getNavigatableDynamics();
                return ResponseResult.success(navigatableDynamics);


            case "missionable":
                List<MissionableDynamic> missionableDynamics = agent.getMissionableDynamics();
                return ResponseResult.success(missionableDynamics);

        }
        return ResponseResult.warn("未知的动力学类型");
    }


    /**********************************FLDMD场域的增删改查******************************************/
    /**
     * 根据id为某一个Agent添加场域
     *
     * @param fldmd  the fldmd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("saveFldmdForAgent")
    @ApiOperation(value = "添加场域", notes = "为仿真模型添加场域配置")
    public ResponseResult saveFldmdForAgent(@RequestBody @ApiParam("场域对象") FldmdDto fldmd,
                                            @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(fldmd.getAgentKey());
        //判断用户是否有修改指定Agent的权限
        boolean flag = agentService.isAccess(agent, userId);
        if (!flag) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }
        Fldmd fldmd1 = new Fldmd();
        BeanUtils.copyProperties(fldmd, fldmd1);
        fldmds.add(fldmd1);
        agent.setFldmds(fldmds);
        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);
        if (agent != null) {
            return ResponseResult.success(fldmd1);
        } else {
            return ResponseResult.none("添加失败");
        }
    }

    /**
     * 根据AgentKey和scKey将感知组件中的感知范围集合、参数与OODA添加到指定Agent中
     *
     * @param agentKey
     * @param scKey
     * @return
     */
    @PostMapping("saveScForAgent")
    @ApiOperation(value = "添加感知组件", notes = "为仿真模型添加感知组件配置")
    public ResponseResult saveScForAgent(@RequestHeader("X-UserId") String userId,
                                         @RequestParam @ApiParam("模型Key") String agentKey,
                                         @RequestParam @ApiParam("感知组件Key") String scKey) {
        ResponseResult result = agentService.saveScForAgent(agentKey, scKey, userId);
        return result;
    }


    /***
     * 修改某一个Agent中的场域
     * @param fldmd the fldmd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateFldmdforAgent")
    @ApiOperation(value = "更新场域", notes = "修改仿真模型的场域配置")
    public ResponseResult updateFldmdforAgent(@RequestBody @ApiParam("场域对象") FldmdDto fldmd,
                                              @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(fldmd.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            return ResponseResult.error("Agent中没有场域");
        }
        Fldmd fldmd1 = new Fldmd();
        BeanUtils.copyProperties(fldmd, fldmd1);

        for (Fldmd fld : fldmds) {
            if (fld.getFldmdkey().equalsIgnoreCase(fldmd.getFldmdkey())) {
                fldmds.remove(fld);
                fldmds.add(fldmd1);
                break;
            }
        }

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);
    }


    /**
     * 删除某一个Agent中的场域
     *
     * @param fldmdKey the fldmd key
     * @param agentKey the agent key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteFldmdforAgent")
    @ApiOperation(value = "删除场域", notes = "删除仿真模型的场域配置")
    public ResponseResult deleteFldmdforAgent(@RequestParam @ApiParam("场域Key") String fldmdKey,
                                              @RequestParam @ApiParam("模型Key") String agentKey,
                                              @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            return ResponseResult.error("场域不存在");
        }

        for (Fldmd fld : fldmds) {
            if (fld.getFldmdkey().equalsIgnoreCase(fldmdKey)) {
                fldmds.remove(fld);
            }
        }
        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);

    }


    /**
     * 根据AgentKey查询所有场域
     *
     * @param agentKey the agent key
     * @return response result
     */
    @PostMapping("selectFldmdForAgent")
    @ApiOperation(value = "查询场域", notes = "查询仿真模型的场域配置")
    public ResponseResult selectFldmdForAgent(@RequestParam @ApiParam("模型Key") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }
        if (agent != null) {
            return ResponseResult.success(fldmds);
        } else {
            return ResponseResult.error("暂无数据");
        }
    }

    /**********************************场域下感知域的增删改查******************************************/


    /**
     * 增加某一个场域下的感知域
     *
     * @param smd    the smd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveSmdforFldmd")
    @ApiOperation(value = "添加感知域", notes = "为场域添加感知域配置")
    public ResponseResult saveSmdforFldmd(@RequestBody @ApiParam("感知域对象") SmdDto smd,
                                          @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(smd.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }


        Smd smd1 = new Smd();
        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equals(smd.getFldmdKey())) {
                List<Smd> smds = fldmd.getSmds();
                if (smds == null || smds.size() == 0) {
                    smds = new ArrayList<>();
                }

                BeanUtils.copyProperties(smd, smd1);
                smds.add(smd1);
                fldmd.setSmds(smds);
                break;
            }
        }
        agent.setFldmds(fldmds);

        agent = agentService.updateAgent(agent, userId);


        if (agent != null) {
            return ResponseResult.success(smd1);
        } else {
            return ResponseResult.none("保存失败");
        }
    }


    /**
     * 修改某一个场域下的感知域
     *
     * @param smd    the smd
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateSmd")
    @ApiOperation(value = "更新感知域", notes = "修改场域的感知域配置")
    public ResponseResult updateSmd(@RequestBody @ApiParam("感知域对象") SmdDto smd,
                                    @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(smd.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<Fldmd> fldmds = agent.getFldmds();
        if (fldmds == null) {
            fldmds = new ArrayList<>();
        }


        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equalsIgnoreCase(smd.getFldmdKey())) {
                List<Smd> smds = fldmd.getSmds();
                if (smds == null || smds.size() == 0) {
                    continue;
                }
                for (Smd smd1 : smds) {
                    if (smd.getModsig().equals(smd1.getModsig())) {
                        smds.remove(smd1);
                        Smd smd2 = new Smd();
                        BeanUtils.copyProperties(smd, smd2);
                        smds.add(smd2);
                    }
                }
                fldmd.setSmds(smds);
                break;
            }
        }
        agent.setFldmds(fldmds);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);
        agent = agentService.updateAgent(agent, userId);

        if (agent != null) {
            return ResponseResult.success(agent);
        } else {
            return ResponseResult.none("修改失败");
        }
    }


    /**
     * 查询某一个场域下的感知域
     *
     * @param agentKey the agent key
     * @return response result
     */
    @PostMapping("selectSmdsByFldmd")
    @ApiOperation(value = "查询某一个场域下的感知域", notes = "查询某一个场域下的感知域")
    public ResponseResult selectSmdsByFldmd(
            @RequestParam @ApiParam("模型Key") String agentKey,
            @RequestParam @ApiParam("场域id") String fldmdKey
    ) {
        Agent agent = agentService.getAgent(agentKey);
        List<Fldmd> fldmds = agent.getFldmds();
        for (Fldmd fldmd : fldmds) {
            if (fldmd.getFldmdkey().equals(fldmdKey)) {
                return ResponseResult.success(fldmd.getSmds());
            }
        }
        return ResponseResult.none("没有找到该场域");
    }

    /**********************************变量增删改查******************************************/

    /**
     * 添加变量
     *
     * @param variable the variable
     * @param userId   the user id
     * @return response result
     */
    @ApiOperation("添加变量")
    @PostMapping("/saveVariable")
    public ResponseResult saveVariable(@RequestBody @ApiParam("变量对象") VariableDto variable,
                                       @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(variable.getAgentKey());
        if (agent == null) {
            return ResponseResult.error("agent不存在");
        }
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }


        //添加varpoll
        List<VarPool> varpool = agent.getVarpool();
        VarPool pool = new VarPool(variable.getVarSig(), variable.getVarDefault());
        varpool.add(pool);
        agent.setVarpool(varpool);

        //添加参数
        List<Variable> vardefs = agent.getVardefs();
        Variable variable1 = new Variable();
        BeanUtils.copyProperties(variable, variable1);
        variable1.setVarIndexCode(vardefs.size());
        vardefs.add(variable1);
        agent.setVardefs(vardefs);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }


        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success(variable1);

    }


//    /**
//     * 修稿变量
//     *
//     * @param variable the variable
//     * @param userId   the user id
//     * @return response result
//     */
//    @ApiOperation("更新变量")
//    @PostMapping("/updateVariable")
//    public ResponseResult updateVariable(@RequestBody @ApiParam("变量对象") VariableDto variable,
//                                         @RequestHeader("X-UserId") String userId) {
//
//        Agent agent = agentService.getAgent(variable.getAgentKey());
//        boolean access = agentService.isAccess(agent,userId);
//        if (!access){
//            return ResponseResult.none("您没有操作" +agent.getAgentName()+"的权限");
//        }
//
//        List<Variable> vardefs = agent.getVardefs();
//        List<VarPool> varpool = agent.getVarpool();
//
//
//        //修改varpool
//        for (VarPool vpool : varpool) {
//            if (variable.getVarSig().equalsIgnoreCase(vpool.getVarSig())) {
//                VarPool pool = new VarPool(variable.getVarSig(), variable.getVarDefault());
//                varpool.remove(vpool);
//                varpool.add(pool);
//                break;
//            }
//        }
//        agent.setVarpool(varpool);
//
//
//        //修改参数
//        for (Variable var : vardefs) {
//            if (variable.getVarSig().equalsIgnoreCase(var.getVarSig())) {
//                System.out.println("修改");
//                Variable variable1 = new Variable();
//                BeanUtils.copyProperties(variable, variable1);
//                vardefs.remove(var);
//                vardefs.add(variable1);
//                break;
//            }
//        }
//        agent.setVardefs(vardefs);
//
//        //判断Agent下的关键字是否重复
//        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
//        if (!duplicate.isEmpty()) {
//            return ResponseResult.warn("重复数据:" + duplicate);
//        }
//
//        AgentError error = agentService.getCheckResult(agent);
//        if (error != null) {
//            return ResponseResult.error(error);
//        }
//
//        agent = agentService.updateAgent(agent, userId);
//
//        return ResponseResult.success(agent);
//    }


    @ApiOperation("更新变量")
    @PostMapping("/updateVariable")
    public ResponseResult updateVariable(@RequestBody @ApiParam("变量对象") VariableDto variable,
                                         @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(variable.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        List<Variable> vardefs = agent.getVardefs();
        List<VarPool> varpool = agent.getVarpool();

        // 修改 varpool
        for (int i = 0; i < varpool.size(); i++) {
            VarPool vpool = varpool.get(i);
            if (variable.getVarSig().equals(vpool.getVarSig())) {
                System.out.println("找到变量：" + vpool.getVarSig());
                vpool = new VarPool(variable.getVarSig(), variable.getVarDefault());
                varpool.set(i, vpool); // 直接替换指定位置的元素，保持顺序
                break;
            }
        }
        agent.setVarpool(varpool);

        // 修改参数
        for (int i = 0; i < vardefs.size(); i++) {
            Variable var = vardefs.get(i);
            if (variable.getVarSig().equals(var.getVarSig())) {

                BeanUtils.copyProperties(variable, var);
                vardefs.set(i, var); // 直接替换指定位置的元素，保持顺序
                break;
            }
        }
        agent.setVardefs(vardefs);

        // 判断 Agent 下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.error("关键字重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getVardefs());
    }


    /**
     * * 删除变量
     *
     * @param agentKey   the agent key
     * @param varKeyword the var keyword
     * @param varSig     the var sig
     * @param userId     the user id
     * @return response result
     */
    @ApiOperation("删除变量")
    @PostMapping("/deleteVariable")
    public ResponseResult deleteVariable(@RequestParam @ApiParam("模型Key") String agentKey,
                                         @RequestParam @ApiParam("变量关键字") String varKeyword,
                                         @RequestParam @ApiParam("参数标签") String varSig,
                                         @RequestHeader("X-UserId") String userId) {
        if (agentKey == null || varKeyword == null) {
            return ResponseResult.error("参数错误");
        }

        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<Variable> vardefs = agent.getVardefs();
        List<VarPool> varpool = agent.getVarpool();


        //删除varpool
        for (VarPool vpool : varpool) {
            if (varSig.equalsIgnoreCase(vpool.getVarSig())) {
                varpool.remove(vpool);
                break;
            }
        }
        agent.setVarpool(varpool);


        //删除参数
        for (Variable var : vardefs) {
            if (varKeyword.equalsIgnoreCase(var.getVarKeyword())) {
                vardefs.remove(var);
                agent.setVardefs(vardefs);
                break;
            }
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);
    }

    /**
     * 查询所有变量
     *
     * @param agentKey the agent key
     * @return all variable
     */
    @ApiOperation("查询变量列表")
    @GetMapping("/getAllVariable")
    public ResponseResult getAllVariable(@RequestParam @ApiParam("模型Key") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        if (agent == null) {
            return ResponseResult.error("agent不存在");
        }

        //添加参数
        List<Variable> vardefs = agent.getVardefs();

        return ResponseResult.success(vardefs);
    }

    /**
     * 根据Id查询所有变量
     *
     * @param agentKey the agent key
     * @param varSig   the var sig
     * @return variable by id
     */
    @ApiOperation("查询变量详情")
    @GetMapping("/getVariableById")
    public ResponseResult getVariableById(@RequestParam @ApiParam("模型Key") String agentKey,
                                          @RequestParam @ApiParam("变量Key") String varSig
    ) {
        Agent agent = agentService.getAgent(agentKey);
        if (agent == null) {
            return ResponseResult.error("agent不存在");
        }

        //添加参数
        List<Variable> vardefs = agent.getVardefs();

        for (Variable var : vardefs) {
            if (var.getVarSig().equals(varSig)) {
                return ResponseResult.success(var);
            }

        }

        return ResponseResult.success(vardefs);
    }


    /**
     * 修改参数顺序
     * @param orderDto
     * @return
     */
    @ApiOperation("修改参数顺序")
    @PostMapping("/setVariableOrder")
    public ResponseResult setVariableOrder(@RequestBody @ApiParam("参数")OrderDto orderDto,
                                           @RequestHeader("X-UserId") String userId){
        Agent agent = agentService.getAgent(orderDto.getAgentKey());
        agent.setVardefs(orderDto.getVardefs());
        agent = agentService.updateAgent(agent, userId);
        return ResponseResult.success(agent.getVardefs());
    }


    /**********************************OODA增删改查******************************************/


    /**
     * 添加OODA数据
     *
     * @param ooda   the ooda
     * @param userId the user id
     * @return response result
     */
    @ApiOperation("添加OODA配置")
    @PostMapping("/saveOODAData")
    public ResponseResult saveOODAData(@RequestBody @ApiParam("OODA对象") OODADto ooda,
                                       @RequestHeader("X-UserId") String userId) {
        if (ooda == null) {
            return ResponseResult.error("参数错误");
        }

        Agent agent = agentService.getAgent(ooda.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        List<OODA> oodas = agent.getOodas();

        if (oodas == null || oodas.size() == 0) {
            oodas = new ArrayList<>();
        }

        OODA ooda2 = new OODA();
        BeanUtils.copyProperties(ooda, ooda2);
        oodas.add(ooda2);


        agent.setOodas(oodas);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success(ooda2);

    }


    /**
     * 修改OODA
     *
     * @param ooda   the ooda
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateOODAData")
    @ApiOperation("更新OODA配置")
    public ResponseResult updateOODADate(@RequestBody @ApiParam("OODA对象") OODADto ooda,
                                         @RequestHeader("X-UserId") String userId) {

        if (ooda == null) {
            return ResponseResult.error("参数错误");
        }

        Agent agent = agentService.getAgent(ooda.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        List<OODA> oodas = agent.getOodas();

        if (oodas == null || oodas.size() == 0) {
            return ResponseResult.error("OODA数据为空");
        }


        // 修改参数
        for (int i = 0; i < oodas.size(); i++) {
            OODA ooda1 = oodas.get(i);
            if (ooda1.getScriptId().equalsIgnoreCase(ooda.getScriptId())) {
                BeanUtils.copyProperties(ooda, ooda1);
                oodas.set(i, ooda1);
                break;
            }
        }
        agent.setOodas(oodas);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success(agent);
    }


    /**
     * 删除OODA
     *
     * @param agentKey the agent key
     * @param scriptId the script id
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteOODAData")
    @ApiOperation("删除OODA配置")
    public ResponseResult deleteOODADate(@RequestParam @ApiParam("模型Key") String agentKey,
                                         @RequestParam @ApiParam("脚本ID") String scriptId,
                                         @RequestHeader("X-UserId") String userId) {

        if (agentKey == null || scriptId == null) {
            return ResponseResult.error("参数错误");
        }

        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        List<OODA> oodas = agent.getOodas();

        for (OODA ooda : oodas) {
            if (scriptId.equals(ooda.getScriptId())) {
                oodas.remove(ooda);
                break;
            }
        }


        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success(agent);
    }

    /**
     * 查询所有OODA
     *
     * @param agentKey the agent key
     * @return all ooda data
     */
    @GetMapping("/getAllOODAData")
    @ApiOperation("查询OODA列表")
    public ResponseResult getAllOODAData(@RequestParam @ApiParam("模型Key") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<OODA> oodas = agent.getOodas();

        return ResponseResult.success(oodas);
    }


    /**
     * 根据Id查询OODA
     *
     * @param agentKey the agent key
     * @param oodaId   the ooda id
     * @return ooda by id
     */
    @GetMapping("/getOODAById")
    @ApiOperation("查询OODA详情")
    public ResponseResult getOODAById(
            @RequestParam @ApiParam("模型Key") String agentKey,
            @RequestParam @ApiParam("OODA ID") String oodaId) {
        Agent agent = agentService.getAgent(agentKey);
        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }

        List<OODA> oodas = agent.getOodas();

        for (OODA ooda : oodas) {
            if (ooda.getScriptId().equalsIgnoreCase(oodaId)) {
                return ResponseResult.success(ooda);
            }
        }

        return ResponseResult.success(oodas);
    }


    /**
     * 修改ooda顺序
     * @param orderDto
     * @return
     */
    @ApiOperation("修改ooda顺序")
    @PostMapping("/setOODAOrder")
    public ResponseResult setOODAOrder(@RequestBody @ApiParam("参数")OrderDto orderDto,
                                           @RequestHeader("X-UserId") String userId){
        Agent agent = agentService.getAgent(orderDto.getAgentKey());
        agent.setOodas(orderDto.getOodas());
        agent = agentService.updateAgent(agent, userId);
        return ResponseResult.success(agent.getOodas());
    }


    /**********************************Action动作增删改查******************************************/

    /**
     * *
     * 添加Action
     *
     * @param action the action
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveAction")
    @ApiOperation("添加Action")
    public ResponseResult saveAction(@RequestBody @ApiParam("Action对象") ActionDto action,
                                     @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(action.getAgentKey());

        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        //获取所有的Action
        List<Action> axns = agent.getAxns();

        if (axns == null || axns.isEmpty()) {
            axns = new ArrayList<>();
        }

        Action newAction = new Action();

        BeanUtils.copyProperties(action, newAction);

        axns.add(newAction);

        agent.setAxns(axns);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agentService.updateAgent(agent, userId);

        return ResponseResult.success(newAction);

    }


    /**
     * *
     * 修改Action
     *
     * @param action the action
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateAction")
    @ApiOperation("修改Action")
    public ResponseResult updateAction(@RequestBody @ApiParam("Action对象") ActionDto action,
                                       @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(action.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<Action> axns = agent.getAxns();

        if (axns == null) {
            return ResponseResult.error("没有找到Action");
        }

        // 修改参数
        for (int i = 0; i < axns.size(); i++) {
            Action axn = axns.get(i);
            if (action.getScriptId().equals(axn.getScriptId())) {
                BeanUtils.copyProperties(action, axn);
                axns.set(i, axn);
                break;
            }
        }

        agent.setAxns(axns);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }


        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("修改成功");

    }


    /**
     * *
     * 删除Action
     *
     * @param agentKey the agent key
     * @param scriptId the script id
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteAction")
    @ApiOperation("删除Action")
    public ResponseResult deleteAction(@RequestParam @ApiParam("AgentKey") String agentKey,
                                       @RequestParam @ApiParam("ScriptId") String scriptId,
                                       @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<Action> axns = agent.getAxns();

        if (axns == null || axns.size() == 0) {
            return ResponseResult.error("没有Action");
        }

        for (Action axn : axns) {
            if (scriptId.equals(axn.getScriptId())) {
                axns.remove(axn);
                break;
            }
        }

        agent.setAxns(axns);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("删除成功");

    }

    /**
     * *
     * 查询所有Action
     *
     * @param agentKey the agent key
     * @return action
     */
    @GetMapping("/getAction")
    @ApiOperation("查询Action")
    public ResponseResult getAction(@RequestParam @ApiParam("AgentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的Action
        List<Action> axns = agent.getAxns();


        return ResponseResult.success(axns);

    }


    /**
     * *
     * 根据Id查询Action
     *
     * @param agentKey the agent key
     * @param scriptId the script id
     * @return action by id
     */
    @GetMapping("/getActionById")
    @ApiOperation("根据Id查询Action")
    public ResponseResult getActionById(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("ScriptId") String scriptId) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的Action
        List<Action> axns = agent.getAxns();

        for (Action axn : axns) {
            if (scriptId.equals(axn.getScriptId())) {
                return ResponseResult.success(axn);
            }
        }


        return ResponseResult.success(axns);

    }


    /**
     * *
     * 根据阵营和装备类型查询动作
     *
     * @param campId   the camp id
     * @param agentKey the jetd sig
     * @return action by camp and jetd
     */
    @GetMapping("/getActionByCampAndJetd")
    @ApiOperation("根据阵营和装备类型查询动作")
    public ResponseResult getActionByCampAndAgentKey(
            @RequestParam @ApiParam("阵营Id") String campId,
            @RequestParam @ApiParam("AgentKey") String agentKey) {
        ResponseResult result = agentService.getActionByCampAndAgentKey(campId, agentKey);
        return result;

    }


    /**
     * 修改动作顺序
     * @param orderDto
     * @return
     */
    @ApiOperation("修改动作顺序")
    @PostMapping("/setActionOrder")
    public ResponseResult setActionOrder(@RequestBody @ApiParam("参数")OrderDto orderDto,
                                       @RequestHeader("X-UserId") String userId){
        Agent agent = agentService.getAgent(orderDto.getAgentKey());
        agent.setAxns(orderDto.getAxns());
        agent = agentService.updateAgent(agent, userId);
        return ResponseResult.success(agent.getAxns());
    }

    /******************************************兴趣点的增删改查*********************************************************/
    /**
     * *
     * 添加兴趣点
     *
     * @param poiDto the poi dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/savePoi")
    @ApiOperation("添加兴趣点")
    public ResponseResult savePoi(@RequestBody @ApiParam("Action对象") PoiDto poiDto,
                                  @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(poiDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<Poi> pois = agent.getPois();

        if (pois == null || pois.size() == 0) {
            pois = new ArrayList<>();
        }

        Poi newPoi = new Poi();

        BeanUtils.copyProperties(poiDto, newPoi);

        pois.add(newPoi);

        agent.setPois(pois);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) return ResponseResult.none("动力学下的插件有非json情况");

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        return ResponseResult.success(newPoi);

    }

    /**
     * 修改兴趣点
     *
     * @param poiDto the poi dto
     * @param userId the user id
     * @return the response result
     */
    @PostMapping("/updatePoi")
    @ApiOperation("修改兴趣点")
    public ResponseResult updatePoi(@RequestBody @ApiParam("Action对象") PoiDto poiDto,
                                    @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(poiDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<Poi> pois = agent.getPois();

        if (pois == null || pois.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }

        // 修改参数
        for (int i = 0; i < pois.size(); i++) {
            Poi poi = pois.get(i);
            if (poiDto.getPoiKey().equals(poi.getPoiKey())) {
                BeanUtils.copyProperties(poiDto, poi);
                pois.set(i, poi);
                break;
            }
        }


        agent.setPois(pois);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success("修改成功");
    }


    /**
     * 删除兴趣点
     *
     * @param agentKey the agent key
     * @param poiKey   the poi key
     * @param userId   the user id
     * @return the response result
     */
    @PostMapping("/deletePoi")
    @ApiOperation("删除兴趣点")
    public ResponseResult deletePoi(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("poiKey") String poiKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<Poi> pois = agent.getPois();

        if (pois == null || pois.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }


        for (Poi poi : pois) {
            if (poiKey.equals(poi.getPoiKey())) {
                pois.remove(poi);
                break;
            }
        }

        agent.setPois(pois);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("删除成功");
    }


    /******************************************子级Agent的增删改查*********************************************************/
    /**
     * *
     * 添加子级agent
     *
     * @param subagentDto the subagent dto
     * @param userId      the user id
     * @return response result
     */
    @PostMapping("/saveSubAgent")
    @ApiOperation("添加子级agent")
    public ResponseResult saveSubAgent(@RequestBody @ApiParam("子级agent对象") SubAgentDto subagentDto,
                                       @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(subagentDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的子级agent
        List<SubAgent> subAgents = agent.getSubagents();


        if (subAgents == null || subAgents.size() == 0) {
            subAgents = new ArrayList<>();
        }

        SubAgent subAgent = new SubAgent();

        BeanUtils.copyProperties(subagentDto, subAgent);

        subAgents.add(subAgent);

        agent.setSubagents(subAgents);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }


        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success(subAgent);

    }

    /**
     * 修改兴趣点
     *
     * @param subagentDto the subagent dto
     * @param userId      the user id
     * @return the response result
     */
    @PostMapping("/updateSubAgent")
    @ApiOperation("修改子级agent")
    public ResponseResult updateSubAgent(@RequestBody @ApiParam("子级agent对象") SubAgentDto subagentDto,
                                         @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(subagentDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<SubAgent> subagents = agent.getSubagents();

        if (subagents == null || subagents.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }

        // 修改参数
        for (int i = 0; i < subagents.size(); i++) {
            SubAgent subAgent = subagents.get(i);
            if (subagentDto.getAsmKey().equals(subAgent.getAsmKey())) {
                BeanUtils.copyProperties(subagentDto, subAgent);
                subagents.set(i, subAgent);
                break;
            }
        }

        agent.setSubagents(subagents);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("修改成功");
    }


    /**
     * 删除子级agent
     *
     * @param agentKey the agent key
     * @param asmKey   the asm key
     * @param userId   the user id
     * @return the response result
     */
    @PostMapping("/deleteSubAgent")
    @ApiOperation("删除子级Agent")
    public ResponseResult deleteSubAgent(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("poiKey") String asmKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<SubAgent> subagents = agent.getSubagents();

        if (subagents == null || subagents.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }


        for (SubAgent subAgent : subagents) {
            if (asmKey.equals(subAgent.getAsmKey())) {
                subagents.remove(subAgent);
                break;
            }
        }

        agent.setSubagents(subagents);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("删除成功");
    }


    /**
     * 获取子级agent
     *
     * @param agentKey the agent key
     * @return the sub agent
     */
    @GetMapping("/getSubAgent")
    @ApiOperation("获取子级Agent")
    public ResponseResult getSubAgent(
            @RequestParam @ApiParam("AgentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的Action
        List<SubAgent> subagents = agent.getSubagents();


        return ResponseResult.success(subagents);
    }


    /**
     * 根据父级agent和子级agent检查是否为有向无环
     *
     * @param agentParent the agent parent
     * @param agentChild  the agent child
     * @return sub agent relation
     */
    @GetMapping("getSubAgentRelation")
    @ApiOperation("检查是否为有向无环,true为有环")
    public ResponseResult getSubAgentRelation(
            @RequestParam @ApiParam("父级agentKey") String agentParent,
            @RequestParam @ApiParam("子级agentKey") String agentChild
    ) {

        Boolean flag = agentService.getSubAgent(agentParent, agentChild);
        return ResponseResult.success(flag);
    }


    /******************************************行为树的增删改查*********************************************************/


    /**
     * 添加行为树
     *
     * @param btDto  the bt dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveBehaviorTree")
    @ApiOperation("添加行为树")
    public ResponseResult saveBehaviorTree(@RequestBody @ApiParam("行为树对象") BehaviorTreeDto btDto,
                                           @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(btDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的行为树
        List<BehaviorTree> bts = agent.getBts();

        if (bts == null || bts.size() == 0) {
            bts = new ArrayList<>();
        }

        BehaviorTree bt = new BehaviorTree();

        BeanUtils.copyProperties(btDto, bt);

        bts.add(bt);

        agent.setBts(bts);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success(bt);

    }

    /**
     * 修改行为树
     *
     * @param btDto  the bt dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateBehaviorTree")
    @ApiOperation("修改行为树")
    public ResponseResult updateBehaviorTree(@RequestBody @ApiParam("行为树对象") BehaviorTreeDto btDto,
                                             @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(btDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有行为树
        List<BehaviorTree> bts = agent.getBts();

        if (bts == null || bts.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }


        // 修改参数
        for (int i = 0; i < bts.size(); i++) {
            BehaviorTree bt = bts.get(i);
            if (btDto.getBtKey().equals(bt.getBtKey())) {
                BeanUtils.copyProperties(btDto, bt);
                bts.set(i, bt);
                break;
            }
        }

        agent.setBts(bts);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);
        if (agent == null) {
            return ResponseResult.none("动力学下的插件有非json情况");
        }

        return ResponseResult.success("修改成功");
    }


    /**
     * 删除行为树
     *
     * @param agentKey the agent key
     * @param btKey    the bt key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteBehaviorTree")
    @ApiOperation("删除行为树")
    public ResponseResult deleteBehaviorTree(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("行为树Key") String btKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有行为树
        List<BehaviorTree> bts = agent.getBts();

        if (bts == null || bts.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }


        for (BehaviorTree bt : bts) {
            if (btKey.equals(bt.getBtKey())) {
                bts.remove(bt);
                break;
            }
        }

        agent.setBts(bts);

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success("删除成功");
    }


    /**
     * 获取某一个Agent下的行为树列表
     *
     * @param agentKey the agent key
     * @return behavior tree
     */
    @GetMapping("getBehaviorTree")
    @ApiOperation("获取某一个Agent下的行为树列表")
    public ResponseResult getBehaviorTree(@RequestParam @ApiParam("父级agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        return ResponseResult.success(agent.getBts());
    }


    /**
     * 查询树节点
     *
     * @param agentKey the agent key
     * @param btKey    the bt key
     * @param nodeKey  the node key
     * @return response result
     */
    @PostMapping("/selectTreeNode")
    @ApiOperation("查询树节点")
    public ResponseResult selectTreeNode(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("行为树Key") String btKey,
            @RequestParam @ApiParam("树节点Key") String nodeKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有行为树
        List<BehaviorTree> bts = agent.getBts();

        if (bts == null || bts.size() == 0) {
            return ResponseResult.error("没有兴趣点");
        }


        for (BehaviorTree bt : bts) {
            if (btKey.equals(bt.getBtKey())) {
                List<BehaviorNode> nodes = bt.getBtnds();
                for (BehaviorNode node : nodes) {
                    if (nodeKey.equals(node.getBtndkey())) {
                        return ResponseResult.success(node);
                    }
                }
                return ResponseResult.error("没有找到节点");
            }
        }

        return ResponseResult.success("删除成功");
    }

    /******************************************协议栈配置的增删改查*********************************************************/


    /**
     * 添加通信栈
     *
     * @param cscDto the csc dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveCommStackConfig")
    @ApiOperation("添加通信栈配置")
    public ResponseResult saveCommStackConfig(@RequestBody @ApiParam("通信栈对象") CommStackConfigDto cscDto,
                                              @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(cscDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
//        CommStackConfig csc = agent.getCommStackConfig();

        CommStackConfig cscNew = new CommStackConfig();

        BeanUtils.copyProperties(cscDto, cscNew);

        agent.setCommStackConfig(cscNew);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);


        return ResponseResult.success(cscNew);

    }

    /**
     * 修改通信栈
     *
     * @param cscDto the csc dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateCommStackConfig")
    @ApiOperation("修改通信栈配置")
    public ResponseResult updateCommStackConfig(@RequestBody @ApiParam("通信栈对象") CommStackConfigDto cscDto,
                                                @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(cscDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
//        CommStackConfig csc = agent.getCommStackConfig();

        CommStackConfig cscNew = new CommStackConfig();

        BeanUtils.copyProperties(cscDto, cscNew);

        agent.setCommStackConfig(cscNew);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);
    }


    /**
     * 添加通信栈
     *
     * @param csDto  the cs dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveCommStack")
    @ApiOperation("添加通信栈")
    public ResponseResult saveCommStack(@RequestBody @ApiParam("通信栈对象") CommStackDto csDto,
                                        @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(csDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        CommStackConfig csc = agent.getCommStackConfig();

        if (csc == null) {
            return ResponseResult.error("agent下没有通信栈配置信息，请先为Agent添加通信展协议配置后再添加通信展协议");
        }

        List<CommStack> commStacks = csc.getCommStacks();

        if (commStacks == null && commStacks.size() == 0) {
            commStacks = new ArrayList<CommStack>();
        }

        //p 判断通信协议栈用途是否唯一
        for (CommStack c : commStacks) {
            String usage = c.getUsage();
            if (csDto.getUsage().equals(usage)) {
                return ResponseResult.error("通信协议栈用途已存在");
            }
        }

        CommStack csNew = new CommStack();

        BeanUtils.copyProperties(csDto, csNew);

        commStacks.add(csNew);

        csc.setCommStacks(commStacks);

        agent.setCommStackConfig(csc);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCommStackConfig());
    }

    /**
     * 修改通信栈
     *
     * @param csDto  the cs dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateCommStack")
    @ApiOperation("修改通信栈")
    public ResponseResult updateCommStack(@RequestBody @ApiParam("通信栈对象") CommStackDto csDto,
                                          @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(csDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        CommStackConfig csc = agent.getCommStackConfig();

        List<CommStack> commStacks = csc.getCommStacks();


        for (CommStack stack : commStacks) {
            if (stack.getCommStackKey().equals(csDto.getCommStackKey())) {

                System.out.println("stack.getCommStackKey() = " + stack.getCommStackKey());
                commStacks.remove(stack);

                CommStack csNew = new CommStack();

                BeanUtils.copyProperties(csDto, csNew);

                commStacks.add(csNew);

                break;
            }
        }


        csc.setCommStacks(commStacks);

        agent.setCommStackConfig(csc);

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCommStackConfig());
    }


    /**
     * 删除通信栈
     *
     * @param agentKey the agent key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteCommStack")
    @ApiOperation("删除通信栈")
    public ResponseResult deleteCommStack(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        agent.setCommStackConfig(null);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success("删除成功");
    }


    /**
     * 获取Agent下所有的协议栈列表
     *
     * @param agentKey the agent key
     * @return all comm stack
     */
    @GetMapping("getAllCommStack")
    @ApiOperation("获取Agent下所有的协议栈列表")
    public ResponseResult getAllCommStack(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取通信栈
        CommStackConfig csc = agent.getCommStackConfig();

        if (csc == null) {
            return ResponseResult.success("没有通信栈");
        }

        List<CommStack> commStacks = csc.getCommStacks();

        return ResponseResult.success(commStacks);
    }


    /**
     * 获取某一个协议栈列表
     *
     * @param agentKey       the agent key
     * @param commonStackKey the common stack key
     * @return comm stack by id
     */
    @GetMapping("getCommStackById")
    @ApiOperation("获取某一个协议栈列表")
    public ResponseResult getCommStackById(
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestParam @ApiParam("commonStack Key") String commonStackKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取通信栈
        CommStackConfig csc = agent.getCommStackConfig();

        if (csc == null) {
            return ResponseResult.success("没有通信栈");
        }

        List<CommStack> commStacks = csc.getCommStacks();

        for (CommStack stack : commStacks) {
            if (stack.getCommStackKey().equals(commonStackKey)) {
                return ResponseResult.success(stack);
            }
        }

        return ResponseResult.success("没有找到对应的协议栈");
    }


    /**
     * 获取某一个协议栈列表
     *
     * @param agentKey       the agent key
     * @param commonStackKey the common stack key
     * @param userId         the user id
     * @return response result
     */
    @PostMapping("deleteCommStackById")
    @ApiOperation("从列表中删除某一个协议栈列表")
    public ResponseResult deleteCommStackById(
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestParam @ApiParam("commonStack Key") String commonStackKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        CommStackConfig csc = agent.getCommStackConfig();

        if (csc == null) {
            return ResponseResult.success("没有通信栈");
        }

        List<CommStack> commStacks = csc.getCommStacks();// 获取到协议栈列表

        for (CommStack stack : commStacks) {
            if (stack.getCommStackKey().equals(commonStackKey)) {
                commStacks.remove(stack);
                break;
            }

        }
        csc.setCommStacks(commStacks);
        agent.setCommStackConfig(csc);
        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCognitiveConfig());
    }

    /**
     * 实现的功能：1.实现在mongodb数据库中的添加agent，2.实现根据参数从mongodb中查询出来数据进行更改
     * 1.实现修改pluginsettings
     * 2.根据agentKey来查agent，这个key是封装后的dto（包括key和pluginsettings）
     * 3.@RequestBody @ApiParam("Agent对象") Agent agent要修改后的实现修改pluginsettings
     * 4.层层套进拿到pluginsettings数据，然后将修改后的pluginsettings设置给agent中的
     * 5.然后将该agent保存到数据库中。
     *
     * @param agentKeyPluginDto the agent key plugin dto
     * @param userId            the user id
     * @return response result
     */
    @ApiOperation("修改pluginSettings保存到数据库")
    @PostMapping("updateAgentPluginSettings")
    public ResponseResult updateAgentPluginSettings(@RequestBody @ApiParam("key和pluginSettings") AgentKeyPluginDto agentKeyPluginDto,
                                                    @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKeyPluginDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
//        agent.getCommStackConfig().getCommStacks().get(0).getComStackLayers().get(0).setPluginSettings(agentKeyPluginDto.getPluginSettings());

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);

    }


    /******************************************条令的增删改查*********************************************************/


    /**
     * 添加条令
     *
     * @param dtDto  the dt dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveDoctrine")
    @ApiOperation("添加条令")
    public ResponseResult saveDoctrine(@RequestBody @ApiParam("条令对象") DoctrineDto dtDto,
                                       @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(dtDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取条令
        List<Doctrine> doctrines = agent.getDoctrines();

        if (doctrines == null) {
            doctrines = new ArrayList<>();
        }

        Doctrine doctrine = new Doctrine();

        BeanUtils.copyProperties(dtDto, doctrine);

        doctrines.add(doctrine);

        agent.setDoctrines(doctrines);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(doctrine);
    }

    /**
     * 修改条令
     *
     * @param dtDto  the dt dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateDoctrine")
    @ApiOperation("修改条令")
    public ResponseResult updateDoctrine(@RequestBody @ApiParam("条令对象") DoctrineDto dtDto,
                                         @RequestHeader("X-UserId") String userId) {
        System.out.println(dtDto.getDoctTargetCgntvSWSigFeats());
        Agent agent = agentService.getAgent(dtDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        List<Doctrine> doctrines = agent.getDoctrines();

        Doctrine doctrine = new Doctrine();

        BeanUtils.copyProperties(dtDto, doctrine);

        System.out.println(doctrine.getDoctTargetCgntvSWSigFeats());

        // 假设doctrines是一个List<Doctrine>类型的集合
        // 假设doctrines是一个List<Doctrine>类型的集合


//        for (Doctrine doct : doctrines) {
        for (int i = 0; i < doctrines.size(); i++) {
            Doctrine doct = doctrines.get(i);
            if (doct.getDoctSignature().equals(dtDto.getDoctSignature())) {
                doctrines.set(i, doctrine);
                break;
            }
        }

        agent.setDoctrines(doctrines);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(doctrine);
    }


    /**
     * 删除条令
     *
     * @param agentKey   the agent key
     * @param doctrineId the doctrine id
     * @param userId     the user id
     * @return response result
     */
    @PostMapping("/deleteDoctrine")
    @ApiOperation("删除条令")
    public ResponseResult deleteDoctrine(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("Doctrine 条令指纹") String doctrineId,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<Doctrine> doctrines = agent.getDoctrines();

        if (doctrines == null || doctrines.size() == 0) {
            return ResponseResult.error("没有条令数据");
        }

        for (int i = 0; i < doctrines.size(); i++) {
            Doctrine doct = doctrines.get(i);
            if (doct.getDoctSignature().equals(doctrineId)) {
                doctrines.remove(i);
                break;
            }
        }

        agent.setDoctrines(doctrines);
        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success("删除成功");
    }


    /**
     * 获取Agent下所有的条令
     *
     * @param agentKey the agent key
     * @return all doctrine
     */
    @GetMapping("getAllDoctrine")
    @ApiOperation("获取Agent下所有的条令")
    public ResponseResult getAllDoctrine(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的条令
        List<Doctrine> doctrines = agent.getDoctrines();


        return ResponseResult.success(doctrines);
    }


    /**
     * 根据ID查询条令
     *
     * @param agentKey   the agent key
     * @param doctrineId the doctrine id
     * @return doctrine by id
     */
    @GetMapping("getDoctrineById")
    @ApiOperation("根据ID查询条令")
    public ResponseResult getDoctrineById(
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestParam @ApiParam("doctrineId") String doctrineId) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的条令
        List<Doctrine> doctrines = agent.getDoctrines();

        //根据ID查询条令
        for (Doctrine doctrine : doctrines) {
            if (doctrineId.equals(doctrine.getDoctSignature())) {
                return ResponseResult.success(doctrine);
            }
        }


        return ResponseResult.success(doctrines);
    }


    /******************************************认知域的增删改查*********************************************************/


    /**
     * 新增插件
     *
     * @param cbDto  the cb dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveCognitive")
    @ApiOperation("添加认知域")
    public ResponseResult saveCognitive(@RequestBody @ApiParam("认知域对象") CognitivePluginDto cbDto,
                                        @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(cbDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        CognitiveConfig cognitiveConfig = agent.getCognitiveConfig();

        cognitiveConfig.setPlugins(cbDto.getPlugins());

//        List<CognitivePlugin> plugins = cognitiveConfig.getPlugins();
//
//        CognitivePlugin plugin = new CognitivePlugin();
//
//        BeanUtils.copyProperties(cbDto, plugin);
//
//        plugins.add(plugin);
//
//        cognitiveConfig.setPlugins(plugins);
//
//        agent.setCognitiveConfig(cognitiveConfig);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCognitiveConfig());

    }

    /**
     * 修改认知域
     *
     * @param cbDto  the cb dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateCognitive")
    @ApiOperation("修改认知域")
    public ResponseResult updateCognitive(@RequestBody @ApiParam("认知域对象") CognitivePluginDto cbDto,
                                          @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(cbDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取认知域
        CognitiveConfig cognitiveConfig = agent.getCognitiveConfig();

//        if (cognitiveConfig == null) {
//            return ResponseResult.error("没有认知域数据");
//        }
//
//        List<CognitivePlugin> plugins = cognitiveConfig.getPlugins();
//
//        for (CognitivePlugin plugin : plugins) {
//            if (cbDto.getPluginKey().equals(plugin.getPluginKey())) {
//                BeanUtils.copyProperties(cbDto, plugin);
//                break;
//            }
//        }

        if (cognitiveConfig == null) {
            cognitiveConfig = new CognitiveConfig();

        }

        cognitiveConfig.setPlugins(cbDto.getPlugins());

        agent.setCognitiveConfig(cognitiveConfig);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCognitiveConfig());
    }


    /**
     * 删除认知域
     *
     * @param agentKey  the agent key
     * @param pluginKey the plugin key
     * @param userId    the user id
     * @return response result
     */
    @PostMapping("/deleteCognitive")
    @ApiOperation("删除认知域")
    public ResponseResult deleteCognitive(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("认知域插件列表") String pluginKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);

        CognitiveConfig cognitiveConfig = agent.getCognitiveConfig();

        if (cognitiveConfig == null) {
            return ResponseResult.error("没有认知域数据");
        }

        List<CognitivePlugin> plugins = cognitiveConfig.getPlugins();

        if (plugins == null || plugins.size() == 0) {
            return ResponseResult.error("没有认知域插件数据");
        }

        for (CognitivePlugin plugin : plugins) {
            if (pluginKey.equals(plugin.getPluginKey())) {
                plugins.remove(plugin);
                break;
            }
        }

        cognitiveConfig.setPlugins(plugins);

        agent.setCognitiveConfig(cognitiveConfig);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getCognitiveConfig());
    }


    /**
     * 获取Agent下所有的认知域
     *
     * @param agentKey the agent key
     * @return all cognitive
     */
    @GetMapping("getAllCognitive")
    @ApiOperation("获取Agent下所有的认知域")
    public ResponseResult getAllCognitive(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的认知域
        CognitiveConfig cognitiveConfig = agent.getCognitiveConfig();


        return ResponseResult.success(cognitiveConfig);
    }


    /******************************************装备Agent分类代码的增删改查*********************************************************/


    /**
     * 添加装备分类代码
     *
     * @param codedto the codedto
     * @param userId  the user id
     * @return response result
     */
    @PostMapping("/saveJetdsCode")
    @ApiOperation("添加装备分类代码")
    public ResponseResult saveJetdsCode(@RequestBody @ApiParam("装备分类代码对象") AgentJetdsCodeDto codedto,
                                        @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(codedto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        List<AgentJetdsCode> agentJetdsCodes = agent.getAgentJetdsCodes();

        if (agentJetdsCodes == null) {
            agentJetdsCodes = new ArrayList<>();
        }


        AgentJetdsCode code = new AgentJetdsCode();

        BeanUtils.copyProperties(codedto, code);

        agentJetdsCodes.add(code);

        agent.setAgentJetdsCodes(agentJetdsCodes);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(code);
    }

    /**
     * 修改装备分类代码
     *
     * @param codedto the codedto
     * @param userId  the user id
     * @return response result
     */
    @PostMapping("/updateJetdsCode")
    @ApiOperation("修改装备分类代码")
    public ResponseResult updateJetdsCode(@RequestBody @ApiParam("装备分类代码对象") AgentJetdsCodeDto codedto,
                                          @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(codedto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取装备分类代码
        List<AgentJetdsCode> agentJetdsCodes = agent.getAgentJetdsCodes();

        AgentJetdsCode code = new AgentJetdsCode();

        BeanUtils.copyProperties(codedto, code);

        // 使用 Stream API 替换集合中的整个对象
        List<AgentJetdsCode> agentJetdsCodeList = agentJetdsCodes.stream()
                .map(ajetdcode -> ajetdcode.getAgentJetdsCodeSig() == code.getAgentJetdsCodeSig() ? code : ajetdcode)
                .collect(Collectors.toList());

        agent.setAgentJetdsCodes(agentJetdsCodeList);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success("修改成功");
    }


    /**
     * 删除装备分类代码
     *
     * @param agentKey      the agent key
     * @param ajetdsCodeSig the ajetds code sig
     * @return response result
     */
    @PostMapping("/deleteJetdsCode")
    @ApiOperation("删除装备分类代码")
    public ResponseResult deleteJetdsCode(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("Doctrine 装备分类代码指纹") String ajetdsCodeSig,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<AgentJetdsCode> agentJetdsCodes = agent.getAgentJetdsCodes();

        if (agentJetdsCodes == null || agentJetdsCodes.size() == 0) {
            return ResponseResult.error("没有转隔壁分类代码数据");
        }


        List<AgentJetdsCode> newAjetds = agentJetdsCodes.stream()
                .filter(code -> code.getAgentJetdsCodeSig() != ajetdsCodeSig)
                .collect(Collectors.toList());

        agent.setAgentJetdsCodes(newAjetds);

        return ResponseResult.success("删除成功");
    }


    /**
     * 获取Agent下所有的装备分类代码
     *
     * @param agentKey the agent key
     * @return all jetds code
     */
    @GetMapping("getAllJetdsCode")
    @ApiOperation("获取Agent下所有的装备分类代码")
    public ResponseResult getAllJetdsCode(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的装备分类代码
        List<AgentJetdsCode> agentJetdsCodes = agent.getAgentJetdsCodes();


        return ResponseResult.success(agentJetdsCodes);
    }


    /**
     * 获取同阵营下所有的装备分类代码
     *
     * @param campKey the agent key
     * @return all jetds code
     */
    @GetMapping("getJetdsCodeByCamp")
    @ApiOperation("获取同阵营下所有的装备分类代码")
    public ResponseResult getJetdsCodeByCamp(
            @RequestParam @ApiParam("campKey") String campKey) {
        if (campKey == null) {
            return ResponseResult.none("campKey不能为空!");
        }

        //获取所有的装备分类代码
        Set<AgentJetdsCode> agentJetdsCodes = agentService.getJetdsCodeByCamp(campKey);

        return ResponseResult.success(agentJetdsCodes);
    }


    /**********************************时空标记动作增删改查******************************************/

    /**
     * *
     * 添加时空标记
     *
     * @param tsmDto the tsm dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveTimeSpaceMark")
    @ApiOperation("添加TimeSpaceMark")
    public ResponseResult saveTimeSpaceMark(@RequestBody @ApiParam("时空标记对象") TimeSpaceMarkDto tsmDto,
                                            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(tsmDto.getAgentKey());
        if (agent == null) {
            return ResponseResult.error("Agent不存在");
        }
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的时空标记列表
        List<TimeSpaceMark> tsmarks = agent.getTsmarks();

        if (tsmarks == null || tsmarks.size() == 0) {
            tsmarks = new ArrayList<>();
        }

        TimeSpaceMark timeSpaceMark = new TimeSpaceMark();

        BeanUtils.copyProperties(tsmDto, timeSpaceMark);

        tsmarks.add(timeSpaceMark);

        agent.setTsmarks(tsmarks);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }


        AgentError error = agentService.getCheckResult(agent);
        if (error != null) return ResponseResult.error(error);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(timeSpaceMark);

    }


    /**
     * *
     * 修改时空标记
     *
     * @param tsmDto the tsm dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateTimeSpaceMark")
    @ApiOperation("修改TimeSpaceMark")
    public ResponseResult updateTimeSpaceMark(@RequestBody @ApiParam("时空标记对象") TimeSpaceMarkDto tsmDto,
                                              @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(tsmDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<TimeSpaceMark> tsmarks = agent.getTsmarks();

        if (tsmarks == null) {
            return ResponseResult.error("没有找到时空标记");
        }

        for (int i = 0; i < tsmarks.size(); i++) {
            TimeSpaceMark timeSpaceMark = tsmarks.get(i);
            if (tsmDto.getTsmarkKey().equals(timeSpaceMark.getTsmarkKey())) {
                BeanUtils.copyProperties(tsmDto, timeSpaceMark);
                tsmarks.set(i, timeSpaceMark);
                break;
            }
        }

        agent.setTsmarks(tsmarks);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }


        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

       agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);

    }


    /**
     * *
     * 删除时空标记
     *
     * @param agentKey the agent key
     * @param tsmKey   the tsm key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteTimeSpaceMark")
    @ApiOperation("删除TimeSpaceMark")
    public ResponseResult deleteTimeSpaceMark(@RequestParam @ApiParam("AgentKey") String agentKey,
                                              @RequestParam @ApiParam("tsmKey") String tsmKey,
                                              @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取所有的Action
        List<TimeSpaceMark> tsmarks = agent.getTsmarks();

        if (tsmarks == null || tsmarks.size() == 0) {
            return ResponseResult.error("没有Action");
        }

        for (TimeSpaceMark timeSpaceMark : tsmarks) {
            if (tsmKey.equals(timeSpaceMark.getTsmarkKey())) {
                tsmarks.remove(timeSpaceMark);
                break;
            }
        }

        agent.setTsmarks(tsmarks);

       agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent);

    }

    /**
     * *
     * 删除时空标记
     *
     * @param agentKey the agent key
     * @return time space mark
     */
    @GetMapping("/getTimeSpaceMark")
    @ApiOperation("查询TimeSpaceMark")
    public ResponseResult getTimeSpaceMark(@RequestParam @ApiParam("AgentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的Action
        List<TimeSpaceMark> tsmarks = agent.getTsmarks();


        return ResponseResult.success(tsmarks);

    }


    /**
     * *
     * 根据Id删除时空标记
     *
     * @param agentKey  the agent key
     * @param tsmarkKey the tsmark key
     * @return time space mark by id
     */
    @GetMapping("/getTimeSpaceMarkById")
    @ApiOperation("根据id查询TimeSpaceMark")
    public ResponseResult getTimeSpaceMarkById(@RequestParam @ApiParam("AgentKey") String agentKey,
                                               @RequestParam @ApiParam("TsmarkKey") String tsmarkKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的Action
        List<TimeSpaceMark> tsmarks = agent.getTsmarks();

        for (TimeSpaceMark tsmark : tsmarks) {
            if (tsmarkKey.equals(tsmark.getTsmarkKey())) {
                return ResponseResult.success(tsmark);
            }
        }

        return ResponseResult.success(tsmarks);

    }


    /******************************************任务路径的增删改查*********************************************************/


    /**
     * 新增任务路径
     *
     * @param wpsDto the wps dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveWps")
    @ApiOperation("添加任务路径")
    public ResponseResult saveWps(@RequestBody @ApiParam("认知域对象") AgentWaypointDto wpsDto,
                                  @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(wpsDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<AgentWaypoint> waypoints = agent.getWaypoints();
        if (waypoints == null) {
            waypoints = new ArrayList<>();
        }
        AgentWaypoint waypoint = new AgentWaypoint();
        BeanUtils.copyProperties(wpsDto, waypoint);
        waypoints.add(waypoint);
        agent.setWaypoints(waypoints);

        agent = agentService.updateAgent(agent, userId);

        //修改运行样式下的路径(同步路径)
        agentRunningPatternService.syncWaypointsAndSave(agent);


        return ResponseResult.success(waypoint);
    }

//    /**
//     * 修改任务路径
//     *
//     * @param wpsDto the wps dto
//     * @param userId the user id
//     * @return response result
//     */
//    @PostMapping("/updateWps")
//    @ApiOperation("修改任务路径")
//    public ResponseResult updateWps(@RequestBody @ApiParam("认知域对象") AgentWaypointDto wpsDto,
//                                    @RequestHeader("X-UserId") String userId) {
//        Agent agent = agentService.getAgent(wpsDto.getAgentKey());
//        boolean access = agentService.isAccess(agent, userId);
//        if (!access) {
//            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
//        }
//        List<AgentWaypoint> waypoints = agent.getWaypoints();
//        if (waypoints == null) {
//            waypoints = new ArrayList<>();
//        }
//
//        Iterator<AgentWaypoint> iterator = waypoints.iterator();
//        while (iterator.hasNext()) {
//            AgentWaypoint waypoint = iterator.next();
//            if (wpsDto.getWpsKey().equals(waypoint.getWpsKey())) {
//                iterator.remove();
//                waypoint = new AgentWaypoint();
//                BeanUtils.copyProperties(wpsDto, waypoint);
//                waypoints.add(waypoint);
//                break;
//            }
//        }
//        agent.setWaypoints(waypoints);
//
//
//        //判断Agent下的关键字是否重复
//        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
//        if (!duplicate.isEmpty()) {
//            return ResponseResult.warn("重复数据:" + duplicate);
//        }
//
//        AgentError error = agentService.getCheckResult(agent);
//        if (error != null) {
//            return ResponseResult.error(error);
//        }
//
//       agent = agentService.updateAgent(agent, userId);
//
//        return ResponseResult.success(agent.getWaypoints());
//    }

    /**
     * 修改任务路径
     *
     * @param agentKey the wps dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateWpsName")
    @ApiOperation("修改任务路径名称")
    public ResponseResult updateWpsName(
            @RequestParam @ApiParam("仿真模型Key")String agentKey,
            @RequestParam @ApiParam("仿任务路径Key")String wpsKey,
            @RequestParam @ApiParam("关键字")String wpsKeyword,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<AgentWaypoint> waypoints = agent.getWaypoints();
        if (waypoints == null) {
            waypoints = new ArrayList<>();
        }

        Iterator<AgentWaypoint> iterator = waypoints.iterator();
        while (iterator.hasNext()) {
            AgentWaypoint waypoint = iterator.next();
            if (wpsKey.equals(waypoint.getWpsKey())) {
                waypoint.setWpsKeyword(wpsKeyword);
                break;
            }
        }
        agent.setWaypoints(waypoints);


        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent  = agentService.updateAgent(agent, userId);
        //修改运行样式下的路径(同步路径)
        agentRunningPatternService.syncWaypointsAndSave(agent);

        return ResponseResult.success(agent.getWaypoints());
    }


    /**
     * 删除任务路径
     *
     * @param agentKey the agent key
     * @param wpsKey   the wps key
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteWps")
    @ApiOperation("删除任务路径")
    public ResponseResult deleteWps(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("认知域插件列表") String wpsKey,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<AgentWaypoint> waypoints = agent.getWaypoints();
        if (waypoints == null) {
            return ResponseResult.error("没有任务路径数据");
        }
        Iterator<AgentWaypoint> iterator = waypoints.iterator();

        while (iterator.hasNext()) {
            AgentWaypoint waypoint = iterator.next();
            if (waypoint.getWpsKey().equals(wpsKey))
                iterator.remove();
        }
        agent.setWaypoints(waypoints);

       agent = agentService.updateAgent(agent, userId);
        //修改运行样式下的路径(同步路径)
        agentRunningPatternService.syncWaypointsAndSave(agent);

        return ResponseResult.success(agent.getWaypoints());
    }


    /**
     * 获取Agent下所有的任务路径
     *
     * @param agentKey the agent key
     * @return all wps
     */
    @GetMapping("getAllWps")
    @ApiOperation("获取Agent下所有的任务路径")
    public ResponseResult getAllWps(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        //获取所有的认知域
        List<AgentWaypoint> waypoints = agent.getWaypoints();
        return ResponseResult.success(waypoints);
    }


    /******************************************评估指标的增删改查*********************************************************/
    /**
     * 添加评估指标
     *
     * @param eiDto  the ei dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/saveEval")
    @ApiOperation("添加评估指标")
    public ResponseResult saveEval(@RequestBody @ApiParam("条令对象") EvalIndexDto eiDto,
                                   @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(eiDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取条令
        List<EvalIndex> evalIndexes = agent.getEvalIndexes();

        if (evalIndexes == null) {
            evalIndexes = new ArrayList<>();
        }

        EvalIndex evalIndex = new EvalIndex();

        BeanUtils.copyProperties(eiDto, evalIndex);

        evalIndexes.add(evalIndex);

        agent.setEvalIndexes(evalIndexes);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agentService.updateAgent(agent, userId);

        return ResponseResult.success(evalIndex);
    }

    /**
     * 修改评估指标
     *
     * @param eiDto  the ei dto
     * @param userId the user id
     * @return response result
     */
    @PostMapping("/updateEval")
    @ApiOperation("修改评估指标")
    public ResponseResult updateEval(@RequestBody @ApiParam("条令对象") EvalIndexDto eiDto,
                                     @RequestHeader("X-UserId") String userId) {

        Agent agent = agentService.getAgent(eiDto.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        //获取通信栈
        List<EvalIndex> evalIndexes = agent.getEvalIndexes();

        EvalIndex evalIndex = new EvalIndex();

        BeanUtils.copyProperties(eiDto, evalIndex);


        for (int i = 0; i < evalIndexes.size(); i++) {
            EvalIndex eval = evalIndexes.get(i);
            if (eval.getEvalIndexSig().equals(eiDto.getEvalIndexSig())) {
                evalIndexes.set(i, evalIndex);
                break;
            }
        }

        agent.setEvalIndexes(evalIndexes);

        //判断Agent下的关键字是否重复
        Map<String, Object> duplicate = agentService.duplicateKwd(agent);
        if (!duplicate.isEmpty()) {
            return ResponseResult.warn("重复数据:" + duplicate);
        }

        AgentError error = agentService.getCheckResult(agent);
        if (error != null) {
            return ResponseResult.error(error);
        }

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getEvalIndexes());
    }


    /**
     * 删除评估指标
     *
     * @param agentKey the agent key
     * @param evalId   the eval id
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/deleteEval")
    @ApiOperation("删除评估指标")
    public ResponseResult deleteEval(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("评估指标指纹") String evalId,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentKey);
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }
        List<EvalIndex> evalIndexes = agent.getEvalIndexes();

        if (evalIndexes == null || evalIndexes.size() == 0) {
            return ResponseResult.error("没有条令数据");
        }

        for (int i = 0; i < evalIndexes.size(); i++) {
            EvalIndex evalIndex = evalIndexes.get(i);
            if (evalIndex.getEvalIndexSig().equals(evalId)) {
                evalIndexes.remove(i);
                break;
            }
        }

        agent.setEvalIndexes(evalIndexes);
        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getEvalIndexes());
    }


    /**
     * 获取Agent下所有的评估指标
     *
     * @param agentKey the agent key
     * @return all eval
     */
    @GetMapping("getAllEval")
    @ApiOperation("获取Agent下所有的评估指标")
    public ResponseResult getAllEval(
            @RequestParam @ApiParam("agentKey") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的条令
        List<EvalIndex> evalIndexes = agent.getEvalIndexes();

        return ResponseResult.success(evalIndexes);
    }


    /**
     * 根据ID查询评估指标
     *
     * @param agentKey the agent key
     * @param evalId   the eval id
     * @return eval by id
     */
    @GetMapping("getEvalById")
    @ApiOperation("根据ID查询评估指标")
    public ResponseResult getEvalById(
            @RequestParam @ApiParam("agentKey") String agentKey,
            @RequestParam @ApiParam("evalId") String evalId) {
        Agent agent = agentService.getAgent(agentKey);

        //获取所有的条令
        List<EvalIndex> evalIndexes = agent.getEvalIndexes();

        //根据ID查询条令
        for (EvalIndex evalIndex : evalIndexes) {
            if (evalId.equals(evalIndex.getEvalIndexSig())) {
                return ResponseResult.success(evalIndex);
            }
        }

        return ResponseResult.success(evalIndexes);
    }


    /******************************************三维模型的增删改查*********************************************************/
//    /**
//     * 修改Agent下绑定的三维模型
//     *
//     * @param agentKey the agent key
//     * @param modelKey   the wps key
//     * @param userId   the user id
//     * @return response result
//     */
//    @PostMapping("/updateAgentModel")
//    @ApiOperation("修改Agent下绑定的三维模型")
//    public ResponseResult updateAgentModel(
//            @RequestParam @ApiParam("AgentKey") String agentKey,
//            @RequestParam @ApiParam("三维模型Id") String modelKey,
//            @RequestHeader("X-UserId") String userId) {
//
//        Agent agent = agentService.updateAgentModel(agentKey, modelKey, userId);
//        boolean access = agentService.isAccess(agent, userId);
//        if (!access) {
//            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
//        }
//        return ResponseResult.success(agent.getModelUrlSymbols());
//    }


    /**
     * 添加仿真模型下的三维模型
     *
     * @param agentModel the minio object
     * @return response result
     */
    @ApiOperation("添加三维模型")
    @PostMapping("/saveAgentModel")
    public ResponseResult saveAgentModel(
            @RequestBody @ApiParam("三维模型对象") AgentModel agentModel,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentModel.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        Model model = new Model();
        BeanUtils.copyProperties(agentModel, model);
        agent.setModel(model);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getModel());

    }


    /**
     * 修改三维模型
     *
     * @param agentModel the minio object
     * @return response result
     */
    @ApiOperation("修改三维模型")
    @PostMapping("/updateAgentModel")
    public ResponseResult updateAgentModel(
            @RequestBody @ApiParam("三维模型对象") AgentModel agentModel,
            @RequestHeader("X-UserId") String userId) {
        Agent agent = agentService.getAgent(agentModel.getAgentKey());
        boolean access = agentService.isAccess(agent, userId);
        if (!access) {
            return ResponseResult.none("您没有操作" + agent.getAgentName() + "的权限");
        }

        Model model = new Model();
        BeanUtils.copyProperties(agentModel, model);
        agent.setModel(model);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getModel());

    }


    /**
     * 查询仿真模型下的三维模型
     *
     * @return response result
     */
    @ApiOperation("查询仿真模型下的三维模型")
    @PostMapping("/getAgentModel")
    public ResponseResult getAgentModel(
            @RequestBody @ApiParam("三维模型对象") String agentKey) {
        Agent agent = agentService.getAgent(agentKey);
        return ResponseResult.success(agent.getModel());

    }


    /**
     * 复制指定的仿真模型下的三维模型到新的仿真模型中
     *
     * @return response result
     */
    @ApiOperation("复制指定的仿真模型下的三维模型到新的仿真模型中")
    @PostMapping("/copyAgentModel")
    public ResponseResult copyAgentModel(
            @RequestParam @ApiParam("三维模型对象") String agentKey,
            @RequestParam @ApiParam("选中的要复制三维模型的仿真模型Id") String agentModelKey,
            @RequestHeader("X-UserId") String userId)    
    {
        if(agentKey==null || agentModelKey==null){
            return ResponseResult.none("参数不能为空");
        }
        Agent agent = agentService.getAgent(agentKey);
        Agent agentModel = agentService.getAgent(agentModelKey);

        if(agent==null || agentModel==null){
            return ResponseResult.none("仿真模型不存在，请检查！");
        }
        Model model = agentModel.getModel();
        if(model==null){
            return ResponseResult.notFound("选择的仿真模型下没有三维模型信息");
        }
        model.setSourceAgentKey(agentModelKey);
        agent.setModel(model);

        agent = agentService.updateAgent(agent, userId);

        return ResponseResult.success(agent.getModel());

    }
}
