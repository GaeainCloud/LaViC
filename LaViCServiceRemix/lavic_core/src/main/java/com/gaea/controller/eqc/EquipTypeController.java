package com.gaea.controller.eqc;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eqc.EquipInfo;
import com.gaea.eqc.pojo.EquipType;
import com.gaea.service.eqc.EquipTypeService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * The type Equip type controller.
 */
@RestController
@Controller("EquipType")
@Api(description = "装备设备类型", tags = "装备设备类型")
public class EquipTypeController {
    @Autowired
    private EquipTypeService equipTypeService;


    /**
     * 发布装备分类
     *
     * @param userId  the user id
     * @param isMerge the is merge
     * @return the response result
     */
    @PostMapping("publishEquipInfo")
    @ApiOperation("发布装备分类")
    public ResponseResult publishEquipInfo(@RequestHeader("X-UserId") String userId,
                                           @RequestParam @ApiParam("是否合并") boolean isMerge) {
        EquipInfo equipInfo = equipTypeService.publishEquipType(userId,isMerge);

        return ResponseResult.success(equipInfo);
    }


    /**
     * 订阅
     *
     * @param userId the user id
     * @return the response result
     */
    @PostMapping("subscribeEquipInfo")
    @ApiOperation("订阅")
    public ResponseResult subscribeEquipInfo(@RequestHeader("X-UserId") String userId) {
        EquipInfo equipInfo = equipTypeService.subscribeEquipType(userId);
        return ResponseResult.success(equipInfo);
    }


    /**
     * 添加装备设备类型
     *
     * @param EquipType the equip type
     * @return response result
     */
    @PostMapping("saveEquipType")
    @ApiOperation("添加装备设备类型")
    public ResponseResult saveEquipType(
            @RequestBody @ApiParam("设备类型对象") EquipType EquipType
    ) {
        EquipType = equipTypeService.saveEquipType(EquipType);
        return ResponseResult.success(EquipType);
    }


    /**
     * 获取所有的设备类型
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return all equip type
     */
    @GetMapping("getAllEquipType")
    @ApiOperation("获取所有的设备类型")
    public ResponseResult getAllEquipType(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize) {
        Page<EquipType> page = equipTypeService.getAllEquipType(pageNum, pageSize);
        return ResponseResult.success(page);
    }


    /**
     * 根据id查询设备类型
     *
     * @param id the id
     * @return equip type by id
     */
    @GetMapping("getEquipTypeById")
    @ApiOperation("根据id查询设备类型")
    public ResponseResult getEquipTypeById(
            @RequestParam(required = true) @ApiParam("设备类型id") String id) {

        EquipType EquipType = equipTypeService.getEquipTypeById(id);
        return ResponseResult.success(EquipType);
    }


    /**
     * 修改设备类型
     *
     * @param EquipType the equip type
     * @return response result
     */
    @PostMapping("updateEquipType")
    @ApiOperation("修改设备类型")
    public ResponseResult updateEquipType(
            @RequestBody @ApiParam("设备类型对象") EquipType EquipType
    ) {
        if (EquipType.getId() == null) {
            return ResponseResult.error("id不能为空");
        }
        EquipType = equipTypeService.saveEquipType(EquipType);
        return ResponseResult.success(EquipType);
    }


    /**
     * 删除设备类型
     *
     * @param ispSig the isp sig
     * @return response result
     */
    @PostMapping("deleteEquipTypeById")
    @ApiOperation("删除设备类型")
    public ResponseResult deleteInstallPositionById(@RequestParam @ApiParam("设备类型id") String ispSig) {
        boolean flag = equipTypeService.deleteEquipType(ispSig);
        if (flag) {
            return ResponseResult.success("删除成功");
        } else {
            return ResponseResult.error("删除失败");
        }
    }


}
