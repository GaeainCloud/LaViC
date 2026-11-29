package com.gaea.controller.agent;


import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.AgentRepoService;
import com.gaea.service.agent.TenantAgentService;
import com.gaea.user.pojo.TenantAgent;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * @Description: Agent仓库控制器
 * @Author: lrr
 * @Date: 2023 /8/16 10:11
 */
@RestController
@Controller("agentRepo")
@Api(description = "装备仓库管理：负责装备代码仓库的创建、配置和管理", tags = "装备仓库管理")
public class AgentRepoController {
    @Autowired
    private AgentRepoService agentRepoService;
    @Autowired
    private TenantAgentService tenantAgentService;

    /**
     * Gets agent repo.
     *
     * @param agentId the agent id
     * @return agent repo
     */
    public ResponseResult getAgentRepo(String agentId) {
        //            //获取用户信息
//            ResponseResult result = userClient.findUserById(userId);
//            Map<Object, Object> data = (Map<Object, Object>) result.getData();
//            LoginUser loginUser = mapper.convertValue(data, LoginUser.class);
//            String username = loginUser.getUsername();
//            String password = Md5Util.encodeByMd5(loginUser.getPassword());
//
//
//            //获取本地仓库地址
//            String localRepo = exportUtil.getAgentLocalRepo() + agentKey;
//
//            //克隆远程仓库
//            gitLabUtil.cloneFile(localRepo, projectUrl, username, password);
//
//
//            //添加Agent和远程仓库commitHash的映射表
//            AgentCommit commit = new AgentCommit();
//            commit.setAgentKey(agentKey);
//            commit.setCommitHash(commitHash);
//            commit = agentCommitService.saveAgentCommit(commit);
        throw new BusinessException(ErrorCode.NOT_FOUND, "接口未实现: getAgentRepo");
    }


    /**
     * 推送Agent到当前用户所在的分支上
     *
     * @param agentKey the agent key
     * @param isMerge  the is merge
     * @param userId   the user id
     * @return response result
     */
    @PostMapping("/pushAgent")
    @ApiOperation("发布Agent")
    public ResponseResult pushAgent(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("是否合并") boolean isMerge,
            @RequestHeader("X-UserId") String userId) {
        String message = agentRepoService.pushAgent(agentKey, userId, isMerge);
        return ResponseResult.success(message);
    }


    /**
     * 推送Agent到当前用户所在的分支上
     *
     * @param agentKey   the agent key
     * @param createUser the create user
     * @param userId     the user id
     * @return response result
     */
    @PostMapping("/pullAgent")
    @ApiOperation("订阅数据")
    public ResponseResult pullAgent(
            @RequestParam @ApiParam("AgentKey") String agentKey,
            @RequestParam @ApiParam("AgentKey") String createUser,
            @RequestHeader("X-UserId") String userId) {
        String message = agentRepoService.pullAgent(agentKey, createUser, userId);
        return ResponseResult.success(message);

    }


    /**
     * 克隆Agent数据
     *
     * @param tenantAgents the tenant agents
     * @param userId       the user id
     * @return response result
     */
    @PostMapping("/cloneAgent")
    @ApiOperation("克隆Agent数据")
    public ResponseResult cloneAgent(
            @RequestBody @ApiParam("需要拉取的Agent列表") List<TenantAgent> tenantAgents,
            @RequestHeader("X-UserId") String userId) {
        List<String> flag = agentRepoService.cloneAgent(tenantAgents, userId);
        if (flag == null) {
            return ResponseResult.success("拉取成功");
        } else {
            return ResponseResult.error(flag);
        }
    }


    /**
     * 查询所有Agent
     *
     * @param agentName the agent name
     * @param userId    the user id
     * @return remote agent
     */
    @GetMapping("getRemoteAgent")
    @ApiOperation("查询所有远程的Agent")
    public ResponseResult getRemoteAgent(
            @RequestParam(required = false) @ApiParam("智能体关键字") String agentName,
            @RequestHeader("X-UserId") String userId) {

        List<TenantAgent> allAgent = tenantAgentService.getRemoteAllAgent(agentName, userId);

        if (allAgent != null && allAgent.size() > 0) {
            return ResponseResult.success(allAgent);
        } else {
            return ResponseResult.notFound("暂无Agent数据");
        }
    }

}
