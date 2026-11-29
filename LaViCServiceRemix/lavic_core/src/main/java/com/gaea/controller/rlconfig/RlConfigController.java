package com.gaea.controller.rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.RlConfig;
import com.gaea.service.rlconfig.RlConfigService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * RlConfigController
 * <p>
 * @author LRR
 * @since 202 6/1/20
 */
@RestController
@Controller("rlConfig")
@Api(description = "强化学习配置", tags = "强化学习配置")
public class RlConfigController {
    @Autowired
    private RlConfigService rlConfigService;


    /**
     * 获取所有的强化学习配置
     * @param configName
     * @param order
     * @param status
     * @param pageNum
     * @param pageSize
     * @return
     */
    @GetMapping("/getAllRlConfig")
    @ApiOperation("获取强化学习配置")
    public ResponseResult getAllRlConfig(
            @RequestParam(required = false) @ApiParam("用户Id") String userId,
            @RequestParam(required = false) @ApiParam("配置名称") String configName,
            @RequestParam(required = false) @ApiParam("排序") String order,
            @RequestParam(required = false) @ApiParam("模型路径") String modelUrl,
            @RequestParam(required = false) @ApiParam("状态") Integer status,
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize
    ) {
        return rlConfigService.getAllRlConfig(userId, configName, order, modelUrl, status, pageNum, pageSize);
    }


    /**
     * 分类获取不同状态下强化学习配置的数量
     * @return
     */
    @GetMapping("/getRlConfigCount")
    @ApiOperation("获取强化学习配置数量")
    public ResponseResult getRlConfigCount(
            @RequestParam(required = false) @ApiParam("用户Id") String userId
    ) {
        return rlConfigService.getRlConfigCount(userId);
    }


    /**
     * 根据id获取强化学习配置
     * @param configSig
     * @return
     */
    @GetMapping("/getRlConfigById")
    @ApiOperation("根据id获取强化学习配置")
    public ResponseResult getRlConfigById(
            @RequestParam(required = false) @ApiParam("配置名称") String configSig
    ) {
        return rlConfigService.getRlConfigById(configSig);
    }

    /**
     * 添加强化学习配置
     * @param rlConfig
     * @return
     */
    @PostMapping("/saveRlConfig")
    @ApiOperation("添加强化学习配置")
    public ResponseResult saveRlConfig(
            @RequestBody @ApiParam("强化学习配置") RlConfig rlConfig,
            @RequestHeader("X-UserId") String userId
    ) {
        return rlConfigService.saveRlConfig(rlConfig, userId);
    }


    /**
     * 修改环境基座信息
     * @param rlConfig
     * @param userId
     * @return
     */
    @PostMapping("/updateRlConfig")
    @ApiOperation("修改强化学习配置")
    public ResponseResult updateRlConfig(
            @RequestBody @ApiParam("强化学习配置") RlConfig rlConfig,
            @RequestHeader("X-UserId") String userId
    ) {
        return rlConfigService.updateRlConfig(rlConfig, userId);
    }

    /**
     * 删除强化学习配置
     * @param configSig
     * @return
     */
    @PostMapping("/deleteRlConfig")
    @ApiOperation("删除强化学习配置")
    public ResponseResult deleteRlConfig(
            @RequestParam(required = false) @ApiParam("配置名称") String configSig
    ) {
        return rlConfigService.deleteRlConfig(configSig);
    }


    /**
     * 执行训练
     * @param configSig
     * @return
     */
    @PostMapping("/runRlConfig")
    @ApiOperation("执行训练")
    public ResponseResult runRlConfig(
            @RequestHeader("X-token") String token,
            @RequestParam(required = false) @ApiParam("配置名称") String configSig
    ) {
        return rlConfigService.runRlConfig(token,configSig);
    }


    /**
     * 执行训练
     * @param configSig
     * @return
     */
    @PostMapping("/stopRlConfig")
    @ApiOperation("停止训练")
    public ResponseResult stopRlConfig(
            @RequestParam(required = false) @ApiParam("配置名称") String configSig
    ) {
        return rlConfigService.stopRlConfig(configSig);
    }
}
