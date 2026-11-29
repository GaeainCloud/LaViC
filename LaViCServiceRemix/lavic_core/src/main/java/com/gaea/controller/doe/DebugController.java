package com.gaea.controller.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.doe.DebugService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;

/**
 * DebugController
 * <p>
 *
 * @author LRR
 * @since 2025/3/7
 */
@RestController
@Controller("debug")
@Api(description = "调试工具", tags = "调试工具")
public class DebugController {

    @Autowired
    private DebugService debugService;


    /**
     * 获取调试数据
     *
     * @param simulationSig
     * @param dbName
     * @return
     */
    @GetMapping("getDebugData")
    @ApiOperation("获取调试数据")
    public ResponseResult getDebugData(@RequestParam @ApiParam("想定Id") String simulationSig,
                                       @RequestParam @ApiParam("运行Id") String doeInstSig,
                                       @RequestParam @ApiParam("表名") String dbName) {
        List<Object> debugData = debugService.getDebugData(simulationSig, doeInstSig, dbName);

        return ResponseResult.success(debugData);
    }
}
