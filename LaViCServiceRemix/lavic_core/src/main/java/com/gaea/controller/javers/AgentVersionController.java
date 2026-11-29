package com.gaea.controller.javers;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.javers.AgentVersionService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestHeader;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;
import java.util.List;


/**
 * AgentVersionController
 * <p>
 * Handles committing and comparing versions of Agent objects using Javers.
 *
 * @author LRR
 * @since 2025/4/22
 */
@RestController
@Controller("AgentVersion")
@Api(description = "Agent 版本管理与比较", tags = "Agent版本")
public class AgentVersionController {
    @Autowired
    private AgentVersionService agentVersionService;

    /**
     * 提交一个 Agent 的当前状态作为一个新版本。
     *
     * @param userId   执行操作的用户 ID (从请求头获取)
     * @param agentKey 要提交版本的 Agent 的唯一标识符
     * @return 操作结果 (Using void as per original, consider ResponseEntity)
     */
    @PostMapping("/commitAgent")
    @ApiOperation("提交一个Agent版本")
    public ResponseResult commitAgent(@RequestHeader("X-UserId") String userId,
                            @RequestParam @ApiParam("要提交版本的 Agent Key") String agentKey){
        agentVersionService.commitAgent(userId, agentKey);
        return ResponseResult.success("提交成功！");
    }

    /**
     * 比较指定 Agent 的两个版本之间的差异，并打印变更详情。
     * 获取实例的所有变更，然后在代码中过滤出指定版本范围内的变更。
     */
    @PostMapping("/compareAgent")
    @ApiOperation("比较 Agent 两个指定版本的数据结构")
    public void compareAgent(
            @RequestParam @ApiParam("要比较的 Agent Key") String agentKey,
            @RequestParam @ApiParam("起始版本号 (较旧, 变更在此版本之后发生)") long version1, // Use long for version
            @RequestParam @ApiParam("结束版本号 (较新, 变更在此版本或之前发生)") long version2) { // Use long for version
        agentVersionService.compareAgent(agentKey, version1, version2);
    }

    /**
     * 查询指定 Agent 的所有可用版本号。
     *
     * @param agentKey 要查询版本的 Agent Key
     * @return 版本号列表 (long)，按升序排列。如果找不到历史记录，则返回空列表。
     */
    @GetMapping("/getAgentVersions") // Using GET as it's a query operation
    @ApiOperation("查询指定 Agent 的所有版本号")
    public ResponseResult getAgentVersions(
            @RequestParam @ApiParam("要查询版本的 Agent Key") String agentKey) {

        List<Long> agentVersions = agentVersionService.getAgentVersions(agentKey);
        return ResponseResult.success(agentVersions);
    }
}
