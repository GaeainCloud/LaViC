package com.gaea.service.doe.impl;

import com.gaea.doe.dto.IntelligenceTemp;
import com.gaea.doe.pojo.Intelligence;
import com.gaea.service.doe.IntelligenceService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Sort;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.Collections;
import java.util.List;

/**
 * @Author lrr
 * @Date 2023/4/7 16:10
 */
@Service
public class IntelligenceServiceImpl implements IntelligenceService {
    @Autowired
    private MongoTemplate mongoTemplate;

    /**
     * 添加情报
     * @param intelligence
     * @return
     */
    @Override
    public Intelligence addIntelligence(Intelligence intelligence) {
        return  mongoTemplate.save(intelligence);
    }

    /**
     * 查询所有情报信息
     * @return
     */
    @Override
    public List<IntelligenceTemp> getAll(Integer pageNum) {
        Query query = new Query();
        query.with(PageRequest.of(pageNum, 10, Sort.by(Sort.Direction.ASC, "questionTime")));
        List<IntelligenceTemp> intelligences = mongoTemplate.find(query, IntelligenceTemp.class);
        if(intelligences==null || intelligences.size()==0){
            Query query2 = new Query().with(Sort.by(Sort.Direction.DESC, "_id")).limit(10);
            intelligences = mongoTemplate.find(query2, IntelligenceTemp.class);
        }
        Collections.reverse(intelligences);
        return intelligences;
    }

    /**
     * 储存421情报信息
     * @param intelligence
     * @return
     */
    @Override
    public IntelligenceTemp saveIntelligence(IntelligenceTemp intelligence) {
        return mongoTemplate.save(intelligence);
    }
}
