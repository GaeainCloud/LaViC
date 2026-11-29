package com.gaea.controller.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.dto.EvalSystemPlanDto;
import com.gaea.eval.pojo.EvalSystemPlan;
import com.gaea.eval.vo.EvalIndexSystemVo;
import com.gaea.service.eval.EvalIndexSysService;
import com.gaea.service.eval.EvalSysService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.multipart.MultipartFile;

import java.util.Collection;
import java.util.List;

/**
 * 评估体系
 */
@RestController
@Controller("EvalSys")
@Api(description = "评估指标体系", tags = "评估指标体系")
public class EvalSysController {
    @Autowired
    private EvalSysService evalSysService;


    /**
     * 添加评估体系
     *
     * @param evalSystem the eval system
     * @return response result
     */
    @PostMapping("/saveEvalSys")
    @ApiParam("评估体系")
    public ResponseResult saveEvalSys(@RequestBody @ApiParam("评估体系") EvalSystemPlan evalSystem,
                                      @RequestHeader("X-UserId") String userId) {
        evalSystem = evalSysService.saveEvalSys(evalSystem,userId);
        return ResponseResult.success(evalSystem);
    }


    /**
     * 获取所有评估体系
     *
     * @return all eval sys
     */
    @GetMapping("/getAllEvalSys")
    @ApiParam("获取所有评估体系")
    public ResponseResult getAllEvalSys(@RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
                                        @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize) {
        List<EvalSystemPlan> evalSystemList = evalSysService.getAllEvalSys(pageSize, pageNum);
        return ResponseResult.success(evalSystemList);
    }

    /**
     * 获取所有评估体系
     *
     * @return all eval sys
     */
    @GetMapping("/getEvalSysById")
    @ApiParam("根据Id获取评估体系")
    public ResponseResult getEvalSysById(@RequestParam @ApiParam("评估体系id") String evalSysSig) {
        EvalSystemPlan evalSys = evalSysService.getEvalSysById(evalSysSig);
        return ResponseResult.success(evalSys);
    }



    /**
     * 删除评估体系
     *
     * @param evalSysSig the eval sys sig
     * @return response result
     */
    @PostMapping("/deleteEvalSys")
    @ApiParam("删除评估体系")
    public ResponseResult deleteEvalSys(@RequestParam @ApiParam("评估体系id") String evalSysSig) {
        boolean flag = evalSysService.deleteEvalSys(evalSysSig);
        return ResponseResult.success(flag);
    }


    /**
     * 导入EvalSys列表
     * @param file EvalSys列表的json文件
     * @param userId token中解析的用户Id，用户id不需要单独传，会从token中解析
     * @return ResponseResult 导入的EvalSys列表/导入失败的提示
     */
    @PostMapping("inputEvalSys")
    @ApiOperation("导入EvalSys")
    public ResponseResult inputEvalSys(@RequestBody @ApiParam("json文件") MultipartFile file,
                                       @RequestHeader("X-UserId") String userId) {
        List<EvalSystemPlan> evalSys = evalSysService.inputEvalSys(file, userId);

        if (evalSys.isEmpty()) {
            return ResponseResult.error("导入失败");
        } else {
            return ResponseResult.success(evalSys);
        }
    }


    /**
     * 导出EvalSys数据
     *
     * @param evalSysIds EvalSys的唯一值
     * @return ResponseEntity  json文件
     */
    @PostMapping("exportEvalSys")
    @ApiOperation("导出EvalSys数据")
    public ResponseEntity exportEvalSys(@RequestParam @ApiParam("agentKey列表") List<String> evalSysIds) {
        ResponseEntity result = evalSysService.exportEvalSys(evalSysIds);
        return result;
    }

    /**
     * 判断评估体系是否重复
     *
     * @param file   需要导入的评估体系 json文件
     * @param userId 当前登录的用户Id
     * @return ResponseResult 文件是否重复/文件是否解析成功
     */
    @PostMapping({"judgeEvalSys"})
    @ApiOperation("判断EvalSys是否重复")
    public ResponseResult judgeEvalSys(@RequestBody @ApiParam("json文件") MultipartFile file,
                                       @RequestHeader("X-UserId") String userId) {
        ResponseResult message = evalSysService.isExistEvalSys(file, userId);
        return message;

    }


    /**
     * 根据体系Id查询所有的评估指标
     * 返回一颗树信息
     *
     * @param evalIndexSysSig the eval index sys sig
     * @return eval tree by sys
     */
    @GetMapping("/getEvalInfoBySys")
    @ApiParam("根据体系Id查询该体系下的所有信息")
    public ResponseResult getEvalInfoBySys(@RequestParam @ApiParam("体系Id")String evalIndexSysSig){
        EvalSystemPlanDto gaeactorEvalSys = evalSysService.getGaeactorEvalSys(evalIndexSysSig);
        return ResponseResult.success(gaeactorEvalSys);
    }






}
