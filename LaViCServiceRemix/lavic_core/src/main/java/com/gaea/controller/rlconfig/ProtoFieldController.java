package com.gaea.controller.rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.ProtoField;
import com.gaea.service.rlconfig.ProtoFieldService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * ProtoFieldController
 * <p>
 * @author LRR
 * @since 2026/1/21
 */
@RestController
@Controller("protoField")
@Api(description = "观测空间配置参数池", tags = "观测空间配置参数池")
public class ProtoFieldController {
    @Autowired
    private ProtoFieldService protoFieldService;


    /**
     * 查询所有的参数
     * @param protoName
     * @param fieldName
     * @param pageNum
     * @param pageSize
     * @return
     */
    @GetMapping("getAllProtoField")
    @ApiOperation("查询所有参数")
    public ResponseResult getAllProtoField(
            @RequestParam @ApiParam("Proto文件名称") String protoName,
            @RequestParam @ApiParam("字段名") String fieldName,
            @RequestParam(required = true, defaultValue = "1") @ApiParam(value = "当前页码") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam(value = "每页条数") String pageSize
    ) {
        return protoFieldService.getAllProtoField(protoName, fieldName, pageNum, pageSize);
    }


    /**
     * 根据Id查询参数
     * @param fieldSig
     * @return
     */
    @GetMapping("getProtoField")
    @ApiOperation("根据Id查询参数")
    public ResponseResult getProtoFieldById(
            @RequestParam @ApiParam("参数Id") String fieldSig
    ) {
        return protoFieldService.getProtoFieldById(fieldSig);
    }


    /**
     * 添加参数
     * @param protoField
     * @return
     */
    @PostMapping("saveField")
    @ApiOperation("保存参数")
    public ResponseResult saveField(
            @RequestBody @ApiParam("Proto文件名称") ProtoField protoField
    ) {
        return protoFieldService.saveField(protoField);
    }


    /**
     * 修改参数
     * @param protoField
     * @return
     */
    @PostMapping("updateField")
    @ApiOperation("修改参数")
    public ResponseResult updateField(
            @RequestBody @ApiParam("参数信息") ProtoField protoField) {
        return protoFieldService.updateField(protoField);
    }
}
