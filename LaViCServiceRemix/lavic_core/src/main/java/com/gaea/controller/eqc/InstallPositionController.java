package com.gaea.controller.eqc;


import com.gaea.cmo.util.ResponseResult;
import com.gaea.eqc.pojo.InstallPosition;
import com.gaea.service.eqc.InstallPositionService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

/**
 * The type Install position controller.
 */
@RestController
@Controller("InstallPosition")
@Api(description = "装备安装位置", tags = "装备安装位置")
public class InstallPositionController {
    @Autowired
    private InstallPositionService installPositionService;


    /**
     * 添加装备安装位置
     *
     * @param installPosition the install position
     * @return response result
     */
    @PostMapping("saveInstallPosition")
    @ApiOperation("添加装备安装位置")
    public ResponseResult saveInstallPosition(
            @RequestBody @ApiParam("安装位置对象") InstallPosition installPosition
    ){
        installPosition = installPositionService.saveInstallPosition(installPosition);
        return ResponseResult.success(installPosition);
    }


    /**
     * 获取所有的安装位置
     *
     * @param pageNum  the page num
     * @param pageSize the page size
     * @return all install position
     */
    @GetMapping("getAllInstallPosition")
    @ApiOperation("获取所有的安装位置")
    public ResponseResult getAllInstallPosition(
            @RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") String pageNum,
            @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") String pageSize){
        Page<InstallPosition> page = installPositionService.getAllInstallPosition(pageNum,pageSize);
        return ResponseResult.success(page);
    }


    /**
     * 根据id查询安装位置
     *
     * @param id the id
     * @return install position by id
     */
    @GetMapping("getInstallPositionById")
    @ApiOperation("根据id查询安装位置")
    public ResponseResult getInstallPositionById(
            @RequestParam(required = true) @ApiParam("安装位置id") String id){

        InstallPosition installPosition = installPositionService.getInstallPositionById(id);
        return ResponseResult.success(installPosition);
    }


    /**
     * 修改安装位置
     *
     * @param installPosition the install position
     * @return response result
     */
    @PostMapping("updateInstallPosition")
    @ApiOperation("修改安装位置")
    public ResponseResult updateInstallPosition(
            @RequestBody @ApiParam("安装位置对象") InstallPosition installPosition
    ){
        if(installPosition.getId() == null){
            return ResponseResult.error("id不能为空");
        }
        installPosition = installPositionService.saveInstallPosition(installPosition);
        return ResponseResult.success(installPosition);
    }


    /**
     * 删除安装位置
     *
     * @param ispSig the isp sig
     * @return response result
     */
    @PostMapping("deleteInstallPositionById")
    @ApiOperation("删除安装位置")
    public ResponseResult deleteInstallPositionById(@RequestParam @ApiParam("安装位置id")String ispSig){
        boolean flag = installPositionService.deleteInstallPosition(ispSig);

        if(flag){
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.error("删除失败");
        }
    }








}
