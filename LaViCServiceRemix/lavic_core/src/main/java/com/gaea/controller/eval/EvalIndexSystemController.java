package com.gaea.controller.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.dto.EvalIndexSystemDto;
import com.gaea.eval.pojo.EvalIndexNode;
import com.gaea.eval.vo.EvalIndexSystemVo;
import com.gaea.service.eval.EvalIndexSysService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.Collection;

/**
 * The type Eval index system controller.
 */
@RestController
@Controller("EvalIndexSystem")
@Api(description = "评估指标", tags = "评估指标")
public class EvalIndexSystemController {
    @Autowired
    private EvalIndexSysService evalIndexSystemService;


    /**
     * 添加评估指标
     *
     * @param evalIndexNode the eval isys dto
     * @return response result
     */
    @PostMapping("saveEvalIndexSys")
    @ApiParam("添加评估指标")
    public ResponseResult saveEvalIndexSys(@RequestBody @ApiParam("评估指标对象") EvalIndexNode evalIndexNode,
                                           @RequestHeader("X-UserId") String userId){
        EvalIndexNode evalIndexSystem = evalIndexSystemService.saveEvalIndexSys(evalIndexNode,userId);
        return ResponseResult.success(evalIndexSystem);
    }

    /**
     * 根据Id查询评估指标信息
     *
     * @param evalIndexSysSig the eval index sys sig
     * @return eval index sys by id
     */
    @GetMapping("getEvalIndexSysById")
    @ApiParam("根据Id查询评估指标信息")
    public ResponseResult getEvalIndexSysById(@RequestParam @ApiParam("评估指标id")String evalIndexSysSig){
        EvalIndexNode evalIndexSystem = evalIndexSystemService.getEvalIndexSysById(evalIndexSysSig);
        return ResponseResult.success(evalIndexSystem);
    }

    /**
     * 修改评估指标
     *
     * @param evalIndexSystem the eval index system
     * @return response result
     */
    @PostMapping("/updateEvalIndexSys")
    @ApiParam("修改评估指标")
    public ResponseResult updateEvalIndexSys(@RequestBody @ApiParam("评估指标") EvalIndexNode evalIndexSystem){
        evalIndexSystem = evalIndexSystemService.updateEvalIndexSys(evalIndexSystem);
        return ResponseResult.success(evalIndexSystem);
    }


    /**
     * 删除评估指标
     *
     * @param evalIndexSysSig the eval index sys sig
     * @return response result
     */
    @PostMapping("/deleteEvalIndexSys")
    @ApiParam("删除评估指标")
    public ResponseResult deleteEvalIndexSys(@RequestParam @ApiParam("评估指标id")String evalIndexSysSig){
        Long flag = evalIndexSystemService.deleteEvalIndexSys(evalIndexSysSig);
        return ResponseResult.success("删除了"+flag + "条指标");
    }

}
