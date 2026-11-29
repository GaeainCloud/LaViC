package com.gaea.controller;
import com.gaea.check.pojo.LavicService;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.CheckService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * The type Check controller.
 */
@RestController("check")
@Controller("check")
@Api(description = "检查服务", tags = "检查服务")
public class CheckController {

    @Autowired
    private CheckService checkService;


    /**
     * 获取所有服务信息
     *
     * @param userId the user id
     * @return all service
     */
    @GetMapping("startMonitor")
    @ApiOperation("开始获取所有服务信息")
    public SseEmitter startMonitor(@RequestHeader("X-UserId") String userId) {
        SseEmitter emitter = new SseEmitter(0L);
        checkService.startMonitor(userId,emitter);
        return emitter;
    }

    /**`
     * 获取所有服务信息
     *
     * @return all service
     */
    @GetMapping("stopMonitor")
    @ApiOperation("停止获取所有服务信息")
    public ResponseResult stopMonitor() {
        checkService.stopMonitor();
        return ResponseResult.success("停止成功！");
    }


    /**
     * 启动服务
     *
     * @param userId      the user id
     * @param serviceName the service name
     * @return response result
     */
    @PostMapping("startService")
    @ApiOperation("启动服务")
    public ResponseResult startService(
            @RequestHeader("X-UserId") String userId,
            @RequestParam @ApiParam("服务名") String serviceName) {
        //重启某个服务
        checkService.restartService(serviceName);
        return ResponseResult.success("重启成功");
    }


    /**
     * 根据服务名获取服务日志
     *
     * @param serviceName the service name
     * @return service log
     */
    @GetMapping("getServiceLog")
    @ApiOperation("获取服务日志")
    public ResponseResult getServiceLog(String serviceName) {
        List<String> serviceLog = checkService.getServiceLog(serviceName);
        return ResponseResult.success(serviceLog);
    }
}
