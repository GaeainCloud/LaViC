package com.gaea.service.plugin.impl;


import com.gaea.cmo.pojo.Audit;
import com.gaea.cmo.util.AuditUtil;
import com.gaea.plugin.pojo.SmdComponent;
import com.gaea.service.plugin.SmdComponentService;
import com.gaea.user.pojo.LoginUser;
import com.mongodb.client.result.DeleteResult;
import lombok.AllArgsConstructor;
import lombok.extern.log4j.Log4j2;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;

import java.util.List;

/**
 * SmdComponentServiceImpl
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/2/6
 */
@Service
@Transactional(rollbackFor = Exception.class) // 遇到Exception时回滚事务
@AllArgsConstructor
@Log4j2(topic = "SmdComponentServiceImpl") // 记录操作日志
public class SmdComponentServiceImpl implements SmdComponentService {
    @Autowired
    private MongoTemplate mongoTemplate;


    /**
     * 获取当前登录的用户
     *
     * @param userId
     * @return
     */
    public LoginUser getCurrentUser(String userId) {
        LoginUser user = mongoTemplate.findById(userId, LoginUser.class);
        assert user != null;
        return user;
    }


    /**
     * 添加感知组件到数据库中
     *
     * @param smdComponent
     * @param userId
     * @return
     */
    @Override
    public SmdComponent saveSmdComponent(SmdComponent smdComponent, String userId) {
        LoginUser currentUser = getCurrentUser(userId);
        Audit audit = smdComponent.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit = AuditUtil.setCreateAudit(currentUser, audit);
        smdComponent.setAudit(audit);
        return mongoTemplate.save(smdComponent);
    }

    /**
     * 修改感知组件
     *
     * @param smdComponent
     * @param userId
     * @return
     */
    @Override
    public SmdComponent updateSmdComponent(SmdComponent smdComponent, String userId) {
        LoginUser currentUser = getCurrentUser(userId);
        Audit audit = smdComponent.getAudit();
        if (audit == null) {
            audit = new Audit();
        }
        audit = AuditUtil.setUpdateAudit(currentUser, audit);
        smdComponent.setAudit(audit);
        return mongoTemplate.save(smdComponent);
    }

    /**
     * 分页查询感知组件
     *
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<SmdComponent> getAllSmdComponent(String pageNum, String pageSize,String smdComponentName,String createdBy) {
        Query query = new Query();
        if (createdBy != null && !createdBy.isEmpty()) {
            query.addCriteria(Criteria.where("audit.createdBy").is(createdBy));
        }

        if (smdComponentName != null && !smdComponentName.isEmpty()) {
            query.addCriteria(Criteria.where("agentName").regex(".*" + smdComponentName + ".*"));
        }
        long count = mongoTemplate.count(query, SmdComponent.class);

        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        query.with(pageable);

        List<SmdComponent> smdComponents = mongoTemplate.find(query, SmdComponent.class);
        return new PageImpl<>(smdComponents, pageable, count);
    }

    /**
     * 根据Id查询感知组件
     *
     * @param agentKey
     * @return
     */
    @Override
    public SmdComponent getSmdComponentByAgentKey(String agentKey) {
        return mongoTemplate.findById(agentKey, SmdComponent.class);
    }

    /**
     * 根据id删除感知组件
     *
     * @param agentKey
     * @return
     */
    @Override
    public boolean deleteSmdComponentByAgentKey(String agentKey) {
        SmdComponent smdComponent = mongoTemplate.findById(agentKey, SmdComponent.class);
        if (smdComponent != null) {
            DeleteResult remove = mongoTemplate.remove(smdComponent);
            return remove.getDeletedCount() > 0;
        }
        return false;
    }
}
