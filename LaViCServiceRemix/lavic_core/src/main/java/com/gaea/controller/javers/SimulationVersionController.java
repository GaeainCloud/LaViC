package com.gaea.controller.javers;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.javers.SimulationVersionService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * SimulationVersionController
 * <p>
 *
 * @author LRR
 * @since 2025/4/25
 */
@RestController
@Controller("simulationVersion")
@Api(description = "想定版本管理", tags = "想定版本管理")
public class SimulationVersionController {

    @Autowired
    private SimulationVersionService simulationVersionService;

    /**
     * 提交一个 想定 的当前状态作为一个新版本。
     *
     * @param userId   执行操作的用户 ID (从请求头获取)
     * @param simulationSig 要提交版本的 想定 的唯一标识符
     * @return 操作结果 (Using void as per original, consider ResponseEntity)
     */
    @PostMapping("/commitSimulation")
    @ApiOperation("提交一个想定版本")
    public ResponseResult commitSimulation(@RequestHeader("X-UserId") String userId,
                                          @RequestParam @ApiParam("要提交版本的 Agent Key") String simulationSig){
        simulationVersionService.commitSimulation(userId, simulationSig);
        return ResponseResult.success("提交成功！");
    }

    /**
     * 比较指定 想定 的两个版本之间的差异，并打印变更详情。
     * 获取想定的所有变更，然后在代码中过滤出指定版本范围内的变更。
     */
    @PostMapping("/compareSimulation")
    @ApiOperation("比较 想定 两个指定版本的数据结构")
    public void compareSimulation(
            @RequestParam @ApiParam("要比较的 Agent Key") String simulationSig,
            @RequestParam @ApiParam("起始版本号 (较旧, 变更在此版本之后发生)") long version1, // Use long for version
            @RequestParam @ApiParam("结束版本号 (较新, 变更在此版本或之前发生)") long version2) { // Use long for version
        simulationVersionService.compareSimulation(simulationSig, version1, version2);
    }

    /**
     * 查询指定想定的所有可用版本号。
     *
     * @param simulationSig 要查询版本的想定id
     * @return 版本号列表 (long)，按升序排列。如果找不到历史记录，则返回空列表。
     */
    @GetMapping("/getSimulationVersions") // Using GET as it's a query operation
    @ApiOperation("查询指定想定的所有版本号")
    public ResponseResult getSimulationVersions(
            @RequestParam @ApiParam("要查询版本的 Agent Key") String simulationSig) {

        List<Long> simulationVersions = simulationVersionService.getSimulationVersions(simulationSig);
        return ResponseResult.success(simulationVersions);
    }
}
