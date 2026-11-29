package com.gaea.service.agent.impl;


import com.gaea.agent.pojo.AgentRelation;
import com.gaea.service.agent.AgentRelationService;
import com.mongodb.client.result.UpdateResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Agent relation service.
 *
 * @Author lrr
 * @Date 2023 /8/16 10:15
 */
@Service
public class AgentRelationServiceImpl implements AgentRelationService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 添加代理关系
     * @param relation
     * @return
     */
    @Override
    public AgentRelation saveRelation(AgentRelation relation) {
        return mongoTemplate.save(relation);
    }

    /**
     * 给很具关系id查询代理关系
     * @param asmkey
     * @return
     */
    @Override
    public AgentRelation getRelation(String asmkey) {
        Query query = new Query(Criteria
                .where("del")
                .is(false)
                .and("asmkey")
                .is(asmkey)
        );
        return mongoTemplate.findById(query, AgentRelation.class);
    }


    /**
     * 删除代理关系
     * @param asmkey
     * @return
     */
    @Override
    public Boolean deleteRelation(String asmkey) {
        Query query=new Query(Criteria
                .where("asmkey").is(asmkey)
        );
        Update update = Update.update("isDel", true);
        UpdateResult upsert = mongoTemplate.upsert(query, update, AgentRelation.class);
        return upsert.getModifiedCount()>0;
    }

    /**
     * 查询所有的代理关系
     * @return
     */
    @Override
    public List<AgentRelation> getAllRelation() {
        Query query = new Query(Criteria
                .where("del")
                .is(false)
        );
        return mongoTemplate.find(query, AgentRelation.class);
    }
}
