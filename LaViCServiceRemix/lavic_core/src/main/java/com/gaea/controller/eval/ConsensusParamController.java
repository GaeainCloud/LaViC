package com.gaea.controller.eval;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.ConsensusParam;
import com.gaea.service.plugin.ConsensusParamService;
import com.gaea.simulation.pojo.Simulation;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * @Description 共识参数控制器
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
@RestController
@Controller("ConsensusParam")
@Api(description = "共识参数控制器", tags = "共识参数控制器")
public class ConsensusParamController {
    @Autowired
    private ConsensusParamService consensusParamService;

    /**
     * 新增共识参数
     *
     * @param param
     * @return 新增的共识参数
     */
    @ApiOperation("新增共识参数")
    @PostMapping("/saveCsParam")
    public ResponseResult saveCsParam(@RequestBody @ApiParam("共识参数对象") ConsensusParam param) {
        param = consensusParamService.saveCsParam(param);
        return ResponseResult.success(param);
    }


    /**
     * 分页获取共识参数列表
     * 根据公式参数名称模糊查询
     *
     * @param csName   共识参数名称
     * @param pageNum  当前页码
     * @param pageSize 每页显示条数
     * @return 查询到的共识参数列表
     */
    @ApiOperation("获取共识参数")
    @GetMapping("/getCsParam")
    public ResponseResult getCsParam(
            @RequestParam(required = false) @ApiParam("共识参数名称") String csName,
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize
    ) {
        Page<ConsensusParam> csParam = consensusParamService.getCsParam(csName, pageNum, pageSize);
        return ResponseResult.success(csParam);
    }


    /**
     * 根据Id查询共识参数
     *
     * @param csId  共识参数ID
     * @return 查询到的共识参数对象
     */
    @ApiOperation("根据Id查询共识参数")
    @GetMapping("/getCsParamById")
    public ResponseResult getCsParamById(@RequestParam(required = true) @ApiParam("共识参数id") String csId) {
        ConsensusParam param = consensusParamService.getCsParamById(csId);
        return ResponseResult.success(param);
    }


    /**
     * 修改共识参数
     * @param param  共识参数对象
     * @return 修改后的共识参数对象
     */
    @ApiOperation("修改共识参数")
    @PostMapping("/updateCsParam")
    public ResponseResult updateCsParam(@RequestBody @ApiParam("共识参数对象") ConsensusParam param) {
        param = consensusParamService.updateCsParam(param);
        return ResponseResult.success(param);
    }


    /**
     * 根据id删除共识参数
     * @param csId
     * @return
     */
    @ApiOperation("根据id删除共识参数")
    @PostMapping("/deleteCsParam")
    public ResponseResult deleteCsParam(@RequestParam @ApiParam("共识参数Id") String csId) {
        boolean flag  = consensusParamService.deleteCsParam(csId);
        return ResponseResult.success(flag);
    }
}
