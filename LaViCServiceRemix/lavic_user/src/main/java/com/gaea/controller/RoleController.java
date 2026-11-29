package com.gaea.controller;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.RoleService;
import com.gaea.user.pojo.Role;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.Arrays;
import java.util.List;

/**
 * The type Role controller.
 *
 * @Author lrr
 * @Date 2023 /6/29 8:48
 */
@RestController
@Controller("role")
@Api(description = "角色控制器", tags = "角色操作接口")
public class RoleController {
    @Autowired
    private RoleService roleService;

    /***
     * 添加角色
     * @param roleName the role name
     * @return response result
     */
    @PostMapping("saveRole")
    @ApiOperation("添加角色")
    public ResponseResult saveRole(
            @RequestParam @ApiParam("角色名") String roleName) {
        Role role = new Role();
        role.setName(roleName);
        role = roleService.saveRole(role);
        if (role != null) {
            return ResponseResult.success("添加成功");
        } else {
            return ResponseResult.error("添加失败");
        }
    }



    /**
     * 查询所有角色
     *
     * @return response result
     */
    @GetMapping("getAllRole")
    @ApiOperation("查询所有角色")
    public ResponseResult getAllRole(){
        List<Role> roles=roleService.getAllRole();
        return ResponseResult.success(roles);
    }



}
