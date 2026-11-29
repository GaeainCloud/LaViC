package com.gaea.controller.model;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.model.pojo.IconType;
import com.gaea.service.model.IconTypeService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * 军标类型管理
 */
@RestController
@Controller("iconType")
@Api(description = "军标类型",tags = "军标类型")
public class IconTypeController {
    @Autowired
    private IconTypeService iconTypeService;


    /**
     * 获取军标类型列表
     *
     * @return icon type list
     * @throws Exception
     */
    @ApiOperation(value = "获取军标类型列表", notes = "获取军标类型列表")
    @GetMapping("getIconTypeList")
    public ResponseResult getIconTypeList() {
        List<IconType> typeList = iconTypeService.getIconTypeList();
        return ResponseResult.success(typeList);
    }

    /**
     * 添加军标类型
     *
     * @param iconType the icon type
     * @return response result
     * @throws Exception
     */
    @ApiOperation(value = "添加军标类型", notes = "添加军标类型")
    @PostMapping("addIconType")
    public ResponseResult addIconType(@RequestBody @ApiParam("军标对象") IconType iconType) {
        iconType = iconTypeService.addIconType(iconType);
        return ResponseResult.success(iconType);
    }

    /**
     * 删除军标类型
     *
     * @param iconTypeId the icon type id
     * @return response result
     * @throws Exception
     */
    @ApiOperation(value = "删除军标类型", notes = "删除军标类型")
    @PostMapping("deleteIconType")
    public ResponseResult deleteIconType(@RequestParam @ApiParam("军标对象") String iconTypeId) {
        boolean flag= iconTypeService.deleteIconType(iconTypeId);
        return ResponseResult.success(flag);
    }

}
