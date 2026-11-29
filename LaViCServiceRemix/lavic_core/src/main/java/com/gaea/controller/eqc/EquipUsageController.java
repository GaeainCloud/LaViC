package com.gaea.controller.eqc;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eqc.pojo.EquipUsage;
import com.gaea.service.eqc.EquipUsageService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * The type Equip usage controller.
 */
@RestController
@Controller("EquipUsage")
@Api(description = "装备设备用途", tags = "装备设备用途")
public class EquipUsageController {
    @Autowired
    private EquipUsageService equipUsageService;


    /**
     * 添加装备设备用途
     *
     * @param EquipUsage the equip usage
     * @return response result
     */
    @PostMapping("saveEquipUsage")
    @ApiOperation("添加装备设备用途")
    public ResponseResult saveEquipUsage(
            @RequestBody @ApiParam("设备用途对象") EquipUsage EquipUsage
    ){
        EquipUsage = equipUsageService.saveEquipUsage(EquipUsage);
        return ResponseResult.success(EquipUsage);
    }


    /**
     * 获取所有的设备用途
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return all equip usage
     */
    @GetMapping("getAllEquipUsage")
    @ApiOperation("获取所有的设备用途")
    public ResponseResult getAllEquipUsage(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize){
        Page<EquipUsage> page = equipUsageService.getAllEquipUsage(pageNum,pageSize);
        return ResponseResult.success(page);
    }


    /**
     * 根据id查询设备用途
     *
     * @param id the id
     * @return equip usage by id
     */
    @GetMapping("getEquipUsageById")
    @ApiOperation("根据id查询设备用途")
    public ResponseResult getEquipUsageById(
            @RequestParam(required = true) @ApiParam("设备用途id") String id){

        EquipUsage EquipUsage = equipUsageService.getEquipUsageById(id);
        return ResponseResult.success(EquipUsage);
    }


    /**
     * 修改设备用途
     *
     * @param EquipUsage the equip usage
     * @return response result
     */
    @PostMapping("updateEquipUsage")
    @ApiOperation("修改设备用途")
    public ResponseResult updateEquipUsage(
            @RequestBody @ApiParam("设备用途对象") EquipUsage EquipUsage
    ){
        if(EquipUsage.getId() == null){
            return ResponseResult.error("id不能为空");
        }
        EquipUsage = equipUsageService.saveEquipUsage(EquipUsage);
        return ResponseResult.success(EquipUsage);
    }


    /**
     * 删除设备用途
     *
     * @param ispSig the isp sig
     * @return response result
     */
    @PostMapping("deleteEquipUsageById")
    @ApiOperation("删除设备类型")
    public ResponseResult deleteEquipUsageById(@RequestParam @ApiParam("设备类型id")String ispSig){
        boolean flag = equipUsageService.deleteEquipUsage(ispSig);

        if(flag){
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.error("删除失败");
        }
    }








}
