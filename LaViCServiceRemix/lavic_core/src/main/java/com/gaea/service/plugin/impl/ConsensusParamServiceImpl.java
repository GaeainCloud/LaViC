package com.gaea.service.plugin.impl;


import com.gaea.eval.pojo.ConsensusParam;
import com.gaea.service.plugin.ConsensusParamService;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.*;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * @Description 共识参数实现类
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
@Service
public class ConsensusParamServiceImpl implements ConsensusParamService {
    @Autowired
    private MongoTemplate mongoTemplate;


    /**
     * 储存共识参数参数到数据库
     * @param param
     * @return
     */
    @Override
    public ConsensusParam saveCsParam(ConsensusParam param) {
        return mongoTemplate.save(param);
    }


    /**
     * 分页查询共识参数
     *
     * @param csName
     * @param pageNum
     * @param pageSize
     * @return
     */
    @Override
    public Page<ConsensusParam> getCsParam(String csName, String pageNum, String pageSize) {
        Pageable pageable = PageRequest.of(Integer.valueOf(pageNum) - 1, Integer.valueOf(pageSize));
        Query query = new Query();
        if (csName != null && !csName.equals("")) {
            query.addCriteria(new Criteria().and("csName").regex(".*" + csName + ".*"));
        }
        long count = mongoTemplate.count(query, ConsensusParam.class);
        query.with(pageable);
        List<ConsensusParam> consensusParams = mongoTemplate.find(query, ConsensusParam.class);
        return new PageImpl<ConsensusParam>(consensusParams, pageable, count);
    }


    /**
     * 根据Id查询共识参数
     * @param csId
     * @return
     */
    @Override
    public ConsensusParam getCsParamById(String csId) {
        return mongoTemplate.findById(csId, ConsensusParam.class);
    }


    /**
     * 修改共识参数
     * @param param
     * @return
     */
    @Override
    public ConsensusParam updateCsParam(ConsensusParam param) {
        return mongoTemplate.save(param);
    }

    /**
     * 删除共识参数
     * @param csId
     * @return
     */
    @Override
    public boolean deleteCsParam(String csId) {
        Query query = new Query(Criteria.where("_id").is(csId));
        ConsensusParam param = mongoTemplate.findOne(query, ConsensusParam.class);
        if (param == null) {
            return false;
        }
        DeleteResult result = mongoTemplate.remove(param);
        return result.getDeletedCount() > 0;
    }
}
