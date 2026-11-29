package com.gaea.service.camp.impl;


import com.gaea.agent.pojo.Agent;
import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.camp.CampService;
import com.gaea.user.pojo.LoginUser;
import com.mongodb.client.MongoClient;
import com.mongodb.client.result.DeleteResult;
import org.jetbrains.annotations.Nullable;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * @Description 参与方服务实现类
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
@Service
public class CampServiceImpl implements CampService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private MongoClient mongo;

    /**
     * 添加阵营
     *
     * @param camp
     * @return
     */
    @Override
    public Camp saveCamp(Camp camp) {
        return mongoTemplate.save(camp);
    }


    /**
     * 查询所有阵营信息
     *
     * @return
     */
    @Override
    public List<Camp> getAllCamp() {
        return mongoTemplate.findAll(Camp.class);
    }

    /**
     * 获取单个阵营信息
     *
     * @param campSig
     * @return
     */
    @Override
    public Camp getCampByCampId(String campSig) {
        return mongoTemplate.findById(campSig, Camp.class);
    }


    /**
     * 根据
     *
     * @param agentCampName
     * @return
     */
    @Override
    public Camp getCampByCampName(String agentCampName) {
        Query query = new Query(Criteria.where("campName").is(agentCampName));
        return mongoTemplate.findOne(query, Camp.class);
    }

    /**
     * 删除阵营
     *
     * @param campSig
     * @return
     */
    @Override
    public ResponseResult deleteCampByCampId(String campSig) {
        ResponseResult warn = isCited(campSig);
        if (warn != null) {
            return warn;
        }

        Camp camp = mongoTemplate.findById(campSig, Camp.class);
        DeleteResult result = mongoTemplate.remove(camp);
        return ResponseResult.success("删除成功！",result.getDeletedCount());
    }


    /**
     * 判断参与方是否被引用
     *
     * @param campSig
     * @return
     */
    private @Nullable ResponseResult isCited(String campSig) {
        //判断是否有关联的Agent
        Query query = new Query(Criteria.where("agentCamp").is(campSig));
        List<Agent> agents = mongoTemplate.find(query, Agent.class);
        if (agents != null || agents.isEmpty()) {
            return ResponseResult.warn("参与方被仿真模型引用，不可操作！");
        }

        Query queryUser = new Query(Criteria.where("camps").in(campSig));
        List<LoginUser> users = mongoTemplate.find(queryUser, LoginUser.class);
        if (users != null || users.isEmpty()) {
            return ResponseResult.warn("参与方被用户引用，不可操作！");
        }
        return null;
    }

    /**
     * 获取内置参与方
     *
     * @return
     */
    @Override
    public Camp getBuiltInCamp() {
        Query query = new Query(Criteria.where("isLeader").is(true));
        return mongoTemplate.findOne(query, Camp.class);
    }

    @Override
    public LoginUser getLoginUser(String userId) {
        return mongoTemplate.findById(userId, LoginUser.class);
    }

    /**
     * 修改参与方
     * @param camp
     * @return
     */
    @Override
    public ResponseResult updateCamp(Camp camp) {
        ResponseResult warn = isCited(camp.getCampSig());
        if (warn != null) {
            return warn;
        }
        camp =mongoTemplate.save(camp);
        return ResponseResult.success("修改成功！",camp);
    }
}
