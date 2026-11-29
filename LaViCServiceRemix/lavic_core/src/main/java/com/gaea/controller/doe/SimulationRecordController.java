package com.gaea.controller.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.dto.DoeResultDto;
import com.gaea.doe.pojo.DoeResult;
import com.gaea.doe.pojo.SimulationRecord;
import com.gaea.service.doe.SimulationRecordService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.apache.xmlbeans.impl.xb.xsdschema.Public;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.http.ResponseEntity;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;

import java.util.List;

/**
 * SimulationRecordController
 * <p>
 *
 * @author LRR
 * @since 2025/5/7
 */
@RestController
@Controller("simulationRecord")
@Api(description = "想定运行记录", tags = "想定运行记录")
public class SimulationRecordController {
    @Autowired
    private SimulationRecordService simulationRecordService;


    /**
     * 获取想定运行记录
     *
     * @param userId
     * @param pageNum
     * @param pageSize
     * @param doeSig
     * @param simulationSig
     * @return
     */
    @GetMapping("/getAllRecord")
    @ApiOperation("获取想定运行记录")
    public ResponseResult getAllRecord(
            @RequestHeader("X-UserId") String userId,
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize,
            @RequestParam(required = false) @ApiParam("实验设计指纹") String doeSig,
            @RequestParam(required = false) @ApiParam("想定Id") String simulationSig) {
        Page<SimulationRecord> records = simulationRecordService.getAllRecord(userId, pageNum, pageSize, doeSig, simulationSig);
        return ResponseResult.success(records);
    }

    /**
     * 获取指定的运行记录的过程性数据
     */
    @PostMapping("/getRecordData")
    @ApiOperation("获取指定的运行记录的过程性数据")
    public ResponseEntity getRecordData(@RequestParam @ApiParam("运行记录Id") String recordSig) {
        return simulationRecordService.getRecordData(recordSig);
    }


    /**
     * 获取指定的运行记录的过程性数据进度信息
     * @return
     */
    @GetMapping("/getRecordDataProgress")
    @ApiOperation("获取指定的运行记录的过程性数据进度信息")
    public SseEmitter getRecordDataProgress(@RequestParam @ApiParam("运行记录Id") String recordSig){
        SseEmitter sseEmitter = new SseEmitter();
        simulationRecordService.getRecordDataProgress(recordSig,sseEmitter);
        return sseEmitter;
    }

    @PostMapping("/getRecordResult")
    @ApiOperation("获取指定的运行记录的结果数据")
    public ResponseEntity getRecordResult(@RequestBody @ApiParam("运行记录Id") List<String> recordSigs) {
        return simulationRecordService.getRecordResult(recordSigs);
    }

    /**
     * 批量删除运行记录
     */
    @PostMapping("/deleteBatchRecord")
    @ApiOperation("批量删除运行记录")
    public ResponseResult deleteBatchRecord(@RequestBody @ApiParam("运行记录Id") List<String> recordSigs) {
        boolean flag = simulationRecordService.deleteBatchRecord(recordSigs);
        if (flag) {
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.fail("删除失败");
        }

    }


    /**
     * 获取所有运行记录的数量情况
     * @return
     */
    @GetMapping("/getRecordCount")
    @ApiOperation("获取所有运行记录的数量情况")
    public ResponseResult getRecordCount() {
        return simulationRecordService.getRecordCount();
    }



}
