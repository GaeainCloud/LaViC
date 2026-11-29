package com.gaea.service.agent.impl;


import com.gaea.agent.pojo.AgentCommit;
import com.gaea.service.agent.AgentCommitService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

/**
 * @Description: Agent提交控制器：该类负责agent与提交号的CRUD
 * @Author: lrr
 * @Date: 2023/12/18 15:43
 */
@Service
public class AgentCommitServiceImpl implements AgentCommitService {

    @Autowired
    private MongoTemplate  mongoTemplate;


    /**
     * 储存Agent提交号
     * @param commit the commit
     * @return
     */
    @Override
    public AgentCommit saveAgentCommit(AgentCommit commit) {
        return mongoTemplate.save(commit);
    }


    /**
     * * 根据AgentKey查询agent信息
     * @param agentKey
     * @return
     */
    @Override
    public AgentCommit getCommitByAgentKey(String agentKey) {
        Query query = new Query(Criteria.where("agentKey").is(agentKey));
        return mongoTemplate.findOne(query, AgentCommit.class);
    }
}
