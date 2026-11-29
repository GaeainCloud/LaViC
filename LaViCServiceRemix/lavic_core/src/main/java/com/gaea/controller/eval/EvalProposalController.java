package com.gaea.controller.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.dto.EvalResultDto;
import com.gaea.eval.pojo.EvalComponent;
import com.gaea.eval.pojo.EvalProposal;
import com.gaea.eval.pojo.EvalResult;
import com.gaea.service.eval.EvalProposalService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

@RestController
@Controller("EvalProposal")
@Api(description = "评估方案", tags = "评估方案")
public class EvalProposalController {
    @Autowired
    private EvalProposalService evalProposalService;


    /**
     * 根据评估方案名称分页模糊查询评估方案
     * @param evalSchemaName
     * @param pageNum
     * @param pageSize
     * @return
     */
    @GetMapping("/getAllEvalProposal")
    @ApiParam("获取所有评估发难")
    public ResponseResult getAllEvalProposal(
            @RequestParam(required = false) @ApiParam("评估关键字") String evalSchemaName,
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize){

        Page<EvalProposal> evalProposalList = evalProposalService.getAllEvalProposal(evalSchemaName, pageNum, pageSize);
        return ResponseResult.success(evalProposalList);
    }


    /**
     * 根据Id获取评估方案
     * @param id
     * @return
     */
    @GetMapping("/getEvalProposalById")
    @ApiParam("根据id获取评估方案")
    public ResponseResult getEvalProposalById(@RequestParam(required = true) @ApiParam("评估方案id") String id) {
        EvalProposal evalProposal = evalProposalService.getEvalProposalById(id);
        return ResponseResult.success(evalProposal);
    }


    /**
     * 保存评估方案
     * @param evalProposal
     * @return
     */
    @PostMapping("/saveEvalProposal")
    @ApiParam("保存评估方案")
    public ResponseResult saveEvalProposal(
            @RequestBody @ApiParam("评估方案对象") EvalProposal evalProposal,
            @RequestHeader("X-UserId") String userId){
        evalProposal = evalProposalService.saveEvalProposal(evalProposal,userId);
        return ResponseResult.success(evalProposal);
    }


    /**
     * 修改评估方案
     * @param evalProposal
     * @param userId
     * @return
     */
    @PostMapping("/updateEvalProposal")
    @ApiParam("修改评估方案")
    public ResponseResult updateEvalProposal(
            @RequestBody @ApiParam("评估方案对象") EvalProposal evalProposal,
            @RequestHeader("X-UserId") String userId){
        evalProposal = evalProposalService.updateEvalProposal(evalProposal,userId);
        return ResponseResult.success(evalProposal);
    }


    /**
     * 根据Id获取评估方案
     * @param id
     * @return
     */
    @PostMapping("/deleteEvalProposalById")
    @ApiParam("根据id删除评估方案")
    public ResponseResult deleteEvalProposalById(@RequestParam(required = true) @ApiParam("评估方案id") String id) {
        boolean flag =  evalProposalService.removeEvalProposal(id);
        return ResponseResult.success(flag);
    }


    /**
     * 运行评估工作流
     * @param evalSchemaSig
     * @return
     */
    @PostMapping("/runEvalProposal")
    @ApiParam("运行评估工作流")
    public ResponseResult runEvalProposal(
            @RequestParam @ApiParam("评估方案Id") String evalSchemaSig){
        EvalProposal evalProposal = evalProposalService.runEvalProposal(evalSchemaSig);
        if(evalProposal == null) {
            return ResponseResult.none("运行失败，请检查上传数据");
        }else{
            return ResponseResult.success(evalProposal);
        }
    }


    /**
     * 修改评估方案下仿真结果数据中的参数
     * @param evalResult
     * @return
     */
    @PostMapping("/updateJsonData")
    @ApiParam("修改评估方案")
    public ResponseResult updateJsonData(
            @RequestBody @ApiParam("评估方案对象") EvalResultDto evalResult){
        EvalProposal evalProposal = evalProposalService.updateJsonData(evalResult);
        return ResponseResult.success(evalProposal);
    }
}
