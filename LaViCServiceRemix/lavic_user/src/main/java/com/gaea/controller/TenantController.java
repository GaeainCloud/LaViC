package com.gaea.controller;

import com.gaea.cmo.exception.BusinessException;
import com.gaea.cmo.exception.ErrorCode;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.TenantService;
import com.gaea.user.pojo.Tenant;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.io.IOException;
import java.util.List;

/**
 * @Description: 租户控制器：该类负责租户的CRUD操作、创建与当前租户信息相匹配的gitlab用户组、获取gitlab token等操作
 * @Author: lrr
 * @Date: 2022/12/18 15:43
 */
@RestController
@Controller("/tenant")
@Api(value = "TenantController", description = "租户控制器", tags = "租户控制器")
public class TenantController {
    @Autowired
    private TenantService tenantService;
    private static final Logger logger = LoggerFactory.getLogger(TenantController.class);


    /**
     * 新增租户
     *
     * @param tenant 租户对象
     * @return 新增租户成功与否提示
     */
    @PostMapping("saveTenant")
    @ApiOperation("新增租户")
    public ResponseResult saveTenant(@RequestBody @ApiParam("租户对象") Tenant tenant) {
        try {
            tenant = tenantService.saveTenant(tenant);
            return ResponseResult.success(tenant);
        } catch (IOException e) {
            logger.error("新增租户失败", e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "新增租户失败", e);
        }
    }


    /**
     * 新增租户对应的gitlab用户组
     *
     * @param tenantId 租户Id
     * @return 新增租户对应的gitlab用户组成功与否提示
     */
    @PostMapping("createGitGroup")
    @ApiOperation("新增租户对应的gitlab用户组")
    public ResponseResult createGitGroup(@RequestParam @ApiParam("租户对象") String tenantId) {
        try {
            String message = tenantService.createGitGroup(tenantId);
            return ResponseResult.success(message);
        } catch (IOException e) {
            logger.error("Failed to create GitLab group", e);
            throw new BusinessException(ErrorCode.SYSTEM_ERROR, "Failed to create GitLab group", e);
        }
    }


    /**
     * 修改租户:
     * 1、先判断是否要启用选中的租户
     * 2、如果需要启用选中的租户，需要先判断当前是否已有启用的租户，如果已有启用的租户，需要先将其他启用的租户关闭之后才可以启用当前选中的租户
     * 3、如果不需要启用租户,则直接修改租户信息即可
     *
     * @param tenant 租户对象
     * @return 修改租户成功与否提示
     */
    @PostMapping("updateTenant")
    @ApiOperation("修改租户")
    public ResponseResult updateTenant(@RequestBody @ApiParam("租户对象") Tenant tenant) {
        if (tenant.isEnable() == true) {
            //获取当前启动用的对象
            Tenant tenantByIsEnable = tenantService.getTenantByIsEnable();
            if (tenantByIsEnable != null) {
                return ResponseResult.warn("当前有启用的租户信息，无法再次设置启用");
            }
        }

        //判断当前租可以启动的DoE数量
        int doeNum = tenantService.getUsedDoE(tenant.getTenantId());

        if(doeNum >tenant.getDoeMaxRunNum()){
            return ResponseResult.warn("当前租户已分配DoE数量：" + doeNum + "，修改后的DoE最大运行数量需要大于"+ doeNum);
        }
        // 调用service方法
        tenant = tenantService.updateTenant(tenant);
        return ResponseResult.success(tenant);
    }


    /**
     * 删除租户
     *
     * @param id 租户Id
     * @return 删除成功与否的提示
     */
    @PostMapping("deleteTenant")
    @ApiOperation("注销租户")
    public ResponseResult deleteTenant(@RequestParam @ApiParam("租户id/租户号") String id) {
        // 调用service方法
        Tenant tenant =  tenantService.updateStates(id,true);
        boolean status = tenant.isDelete();
        if (status) {
            return ResponseResult.success("注销租户成功！该租户将不可用！",null);
        }
        return ResponseResult.none("注销租户失败！");
    }


    /**
     * 删除租户
     *
     * @param id 租户Id
     * @return 删除成功与否的提示
     */
    @PostMapping("activateTenant")
    @ApiOperation("激活租户")
    public ResponseResult activateTenant(@RequestParam @ApiParam("租户id/租户号") String id) {
        // 调用service方法
        Tenant tenant =  tenantService.updateStates(id,false);
        boolean status = tenant.isDelete();
        if (!status) {
            return ResponseResult.success("激活租户成功！",null);
        }
        return ResponseResult.none("注激活租户失败！");
    }



    /**
     * 查询所有租户
     * 根据租户Id/租户号模糊查询
     *
     * @param tenantNum 租户Id/租户号
     * @return 查询到的租户列表
     */
    @GetMapping("findAllTenant")
    @ApiOperation("查询所有租户")
    public ResponseResult findAllTenant(@RequestParam(required = false)@ApiParam("租户id/租户号") String tenantNum) {
        List<Tenant> tenants = tenantService.findAllTenant(tenantNum);
        return ResponseResult.success(tenants);
    }


    /**
     * 根据Id/租号查询租户
     *
     * @param id 租户id/租户号
     * @return 根据Id查询到的租户信息
     */
    @GetMapping("findTenantById")
    @ApiOperation("根据Id/租号查询租户")
    public ResponseResult findTenantById(@ApiParam("租户id/租户号") @RequestParam(required = false) String id) {
        Tenant tenant = tenantService.getTenantById(id);
        return ResponseResult.success(tenant);
    }


    /**
     * 查询当前启用的租户
     *
     * @return 当前启用的租户信息
     */
    @GetMapping("getTenantIsEnable")
    @ApiOperation("查询当前启用的租户")
    public ResponseResult getTenantByIsEnable() {
        Tenant tenants = tenantService.getTenantByIsEnable();
        return ResponseResult.success(tenants);
    }


    /**
     * 修改图标
     *
     * @param tenantNum 租户Ia/租户号
     * @param status 要修改的图标的状态
     * @return 修改后的租户信息
     */
    @PostMapping("updateIconStatus")
    @ApiOperation("修改图标")
    public ResponseResult updateIconStatus(
            @RequestParam @ApiParam("租户号") String tenantNum,
            @RequestParam @ApiParam("状态") boolean status) {
        Tenant tenant = tenantService.getTenantById(tenantNum);
        System.out.println("是否显示图标的参数：" + status);

        tenant.setIconStatus(status);

        tenant = tenantService.updateTenant(tenant);


        return ResponseResult.success(tenant);
    }


}
