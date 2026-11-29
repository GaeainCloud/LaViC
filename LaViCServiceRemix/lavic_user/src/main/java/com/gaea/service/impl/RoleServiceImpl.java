package com.gaea.service.impl;


import com.gaea.service.RoleService;
import com.gaea.user.pojo.Role;
import com.mongodb.BasicDBObject;
import com.mongodb.client.FindIterable;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.List;

/**
 * The type Role service.
 *
 * @Author lrr
 * @Date 2023 /6/29 9:03
 */
@Service
public class RoleServiceImpl implements RoleService {

    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 添加角色
     * @param role
     * @return
     */
    @Override
    public Role saveRole(Role role) {
        return mongoTemplate.save(role);
    }


    /**
     * 查询所有角色
     * @return
     */
    @Override
    public List<Role> getAllRole() {
        return mongoTemplate.findAll(Role.class);
    }

    /**
     *  根据角色id查询角色
     * @param roleId
     * @return
     */
    @Override
    public Role getRoleId(String roleId) {
        return mongoTemplate.findById(roleId, Role.class);
    }

    /**
     * 查询角色信息
     * @param userRoleId
     * @return
     */
    @Override
    public List<Role> getRolesByIds(List<String> userRoleId) {
        Query query =  new Query(Criteria.where("_id").in(userRoleId));
        return mongoTemplate.find(query, Role.class);
    }
}
