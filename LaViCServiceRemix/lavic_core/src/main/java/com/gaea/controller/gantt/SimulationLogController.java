package com.gaea.controller.gantt;


import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.gantt.SimulationLogService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RestController;
import org.springframework.web.servlet.mvc.method.annotation.StreamingResponseBody;

import java.io.BufferedInputStream;
import java.io.FileInputStream;
import java.io.IOException;

@RestController
@Api(description = "七天仿真日志", tags = "仿真日志")
public class SimulationLogController {
    private static final Logger log = LoggerFactory.getLogger(SimulationLogController.class);

    @Autowired
    private SimulationLogService simulationLogService;

    @PostMapping("saveSimulationLog")
    @ApiOperation("执行仿真保存单条数据")
    public ResponseResult saveSimulationLog(@RequestBody @ApiParam("一条日志") String simulationLog) {

        /**
         * 1、一条一条的添加同一仿真下的日志
         * 2、自动保留最近十次的仿真日志
         */
        String simulationLog1 = simulationLogService.saveSimulationLog(simulationLog);
        return ResponseResult.success(simulationLog1);

    }


    private final String filePath = "D:\\allData\\simulationLog\\logfile.log";

    @GetMapping("/streamLogContent")
    @ApiOperation("实时获取日志信息")
    public StreamingResponseBody streamLogContent() {
        return outputStream -> {
            try (BufferedInputStream bis = new BufferedInputStream(new FileInputStream(filePath))) {
                byte[] buffer = new byte[4096]; // 4KB buffer
                int bytesRead;
                // 读取文件并写入输出流，直到文件结束
                while ((bytesRead = bis.read(buffer)) != -1) {
                    outputStream.write(buffer, 0, bytesRead);
                    outputStream.flush(); // 确保数据及时发送
                }
            } catch (IOException e) {
                // 处理异常情况
                log.error("Failed to stream simulation log content, path={}", filePath, e);
                throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to stream simulation log", e);
            }
        };
    }


}

