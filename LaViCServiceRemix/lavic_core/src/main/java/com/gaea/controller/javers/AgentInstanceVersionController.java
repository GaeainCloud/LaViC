package com.gaea.controller.javers;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.javers.AgentInstanceVersionService;
import com.gaea.service.javers.AgentVersionService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * AgentInstanceVersionController
 * <p>
 *
 * @author LRR
 * @since 2025/4/25
 */
@RestController
@Controller("AgentInstVersion")
@Api(description = "实例版本管理与比较", tags = "实例版本管理与比较")
public class AgentInstanceVersionController {
    @Autowired
    private AgentInstanceVersionService agentInstanceVersionService;

    /**
     * 提交一个 实例 的当前状态作为一个新版本。
     *
     * @param userId   执行操作的用户 ID (从请求头获取)
     * @param agentId 要提交版本的 实例 的唯一标识符
     * @return 操作结果 (Using void as per original, consider ResponseEntity)
     */
    @PostMapping("/commitAgentInst")
    @ApiOperation("提交一个实例版本")
    public ResponseResult commitAgentInst(@RequestHeader("X-UserId") String userId,
                                      @RequestParam @ApiParam("要提交版本的 Agent Key") String agentId){
        agentInstanceVersionService.commitAgentInst(userId, agentId);
        return ResponseResult.success("提交成功！");
    }

    /**
     * 比较指定 实例 的两个版本之间的差异，并打印变更详情。
     * 获取实例的所有变更，然后在代码中过滤出指定版本范围内的变更。
     */
    @PostMapping("/compareAgentInst")
    @ApiOperation("比较 实例 两个指定版本的数据结构")
    public void compareAgentInst(
            @RequestParam @ApiParam("要比较的 Agent Key") String agentId,
            @RequestParam @ApiParam("起始版本号 (较旧, 变更在此版本之后发生)") long version1,
            @RequestParam @ApiParam("结束版本号 (较新, 变更在此版本或之前发生)") long version2) {
        System.out.println(agentId + " " + version1 + " " + version2);
        agentInstanceVersionService.compareAgentInst(agentId, version1, version2);
    }

    /**
     * 查询指定实例的所有可用版本号。
     *
     * @param agentId 要查询版本的实例id
     * @return 版本号列表 (long)，按升序排列。如果找不到历史记录，则返回空列表。
     */
    @GetMapping("/getAgentInstVersions") // Using GET as it's a query operation
    @ApiOperation("查询指定实例的所有版本号")
    public ResponseResult getAgentInstVersions(
            @RequestParam @ApiParam("要查询版本的 Agent Key") String agentId) {

        List<Long> agentInstVersions = agentInstanceVersionService.getAgentInstVersions(agentId);
        return ResponseResult.success(agentInstVersions);
    }
}
