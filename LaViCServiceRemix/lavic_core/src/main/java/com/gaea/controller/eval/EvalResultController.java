package com.gaea.controller.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.EvalResult;
import com.gaea.service.eval.EvalResultService;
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
 * EvalResultController
 * 评估结果控制器
 *
 * @author LRR
 * @since 2025/3/18
 */
@RestController
@Controller("EvalResult")
@Api(description = "评估结果控制器", tags = "评估结果控制器")
public class EvalResultController {
    @Autowired
    private EvalResultService evalResultService;


    /**
     * 根据想定名称模糊查询想定评估结果
     * @param simulationName
     * @return
     */
    @ApiOperation("根据想定名称模糊查询想定评估结果")
    @GetMapping("getAllEvalResult")
    public ResponseResult getAllEvalResult(
            @RequestParam(required = false) @ApiParam("想定名称") String simulationName
    ){
        List<EvalResult> results = evalResultService.getAllEvalResult(simulationName);

        return ResponseResult.success(results);
    }


    /**
     * 根据想定名称模糊查询想定评估结果
     * @param evalSig
     * @return
     */
    @ApiOperation("根据id查询想定评估结果")
    @GetMapping("getEvalResultById")
    public ResponseResult getEvalResultById(
            @RequestParam(required = false) @ApiParam("想定名称") String evalSig
    ){
        EvalResult result = evalResultService.getEvalResultById(evalSig);

        return ResponseResult.success(result);
    }


}
