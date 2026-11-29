package com.gaea.service.agent.impl;

import com.gaea.agent.pojo.Agent;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.service.agent.BusinessTypeService;
import com.gaea.simulation.pojo.BusinessType;
import com.gaea.simulation.pojo.Simulation;
import com.mongodb.client.result.DeleteResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * BusinessTypeServiceImpl
 * <p>
 * @author LRR
 * @since 2025/12/16
 */
@Service
public class BusinessTypeServiceImpl  implements BusinessTypeService {
    @Autowired
    private MongoTemplate mongoTemplate;


    @Override
    public ResponseResult saveBusinessType(BusinessType businessType) {
        businessType = mongoTemplate.save(businessType);
        return ResponseResult.success(businessType);
    }

    @Override
    public ResponseResult deleteBusinessType(String businessTypeSig) {
        BusinessType type = mongoTemplate.findById(businessTypeSig, BusinessType.class);
        Query query = new Query(Criteria.where("businessType").is(businessTypeSig));
        if(type.getTypeTag().equals("Agent")) {
            List<Agent> agents = mongoTemplate.find(query, Agent.class);
            if (agents!=null || !agents.isEmpty()){
                return ResponseResult.warn("该业务类型下存在Agent，无法删除");
            }
        }

        if(type.getTypeTag().equals("Simulation")) {
            List<Simulation> sims = mongoTemplate.find(query, Simulation.class);
            if (sims!=null || !sims.isEmpty()){
                return ResponseResult.warn("该业务类型下存在想定，无法删除");
            }
        }

        DeleteResult remove = mongoTemplate.remove(type);
        if (remove.getDeletedCount()>0){
            return ResponseResult.success("删除成功");
        }else{
            return ResponseResult.error("删除失败");
        }
    }



    @Override
    public ResponseResult getBusinessType(String typeTag) {
        Query query = new Query(Criteria.where("typeTag").is(typeTag));
        List<BusinessType> types = mongoTemplate.find(query, BusinessType.class);
        return ResponseResult.success(types);
    }
}
