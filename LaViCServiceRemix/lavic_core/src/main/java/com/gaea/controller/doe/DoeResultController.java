package com.gaea.controller.doe;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.DoeResultDto;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.service.doe.DoeResultService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;

/**
 * The type Doe instance controller.
 */
@RestController
@Controller("doeResult")
@Api(description = "实验设计运行结果", tags = "实验设计运行结果")
public class DoeResultController {
    @Autowired
    private DoeResultService doeInstanceService;

    /**
     * 根据实验设计id查询该配置下的运行信息
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @param doeSig   the doe sig
     * @return instance by config
     */
    @GetMapping("getDoeResultByConfig")
    @ApiOperation("根据实验设计id查询该实验设计配置下的计算结果")
    public ResponseResult getDoeResultByConfig(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestParam @ApiParam("实验设计配置id") String doeSig) {
        Page<DoeResultDto> page = doeInstanceService.getDoeResultByConfig(pageNum, pageSize, doeSig);
        return ResponseResult.success(page);
    }

    /**
     * 根据用户Id查询实验设计配置下的计算结果
     *
     * @return instance by config
     */
    @GetMapping("getDoeResultByUserId")
    @ApiOperation("根据用户Id查询实验设计配置下的计算结果")
    public ResponseResult getDoeResultByUserId(
            @RequestParam @ApiParam("实验设计配置id") String userId) {
        List<DoeResult> page = doeInstanceService.getDoeResultByUserId(userId);
        return ResponseResult.success(page);
    }
}
