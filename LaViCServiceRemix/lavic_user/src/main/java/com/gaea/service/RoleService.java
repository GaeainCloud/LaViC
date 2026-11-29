package com.gaea.service;



import com.gaea.user.pojo.Role;

import java.util.List;

/**
 * The interface Role service.
 *
 * @Author lrr
 * @Date 2023 /6/29 9:03
 */
public interface RoleService {

    /**
     * 添加角色
     *
     * @param role the role
     * @return role
     */
    Role saveRole(Role role);

    /**
     * 查询所有角色
     *
     * @return all role
     */
    List<Role> getAllRole();

    /**
     * 根据角色Id查询角色
     *
     * @param roleId the role id
     * @return role id
     */
    Role getRoleId(String roleId);

    /**
     * 查询角色信息
     *
     * @param userRoleId the user role id
     * @return roles by ids
     */
    List<Role> getRolesByIds(List<String> userRoleId);
}
