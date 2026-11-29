package com.gaea.service.plugin.impl;

import com.gaea.plugin.pojo.csplugin.Engine;
import com.gaea.plugin.pojo.csplugin.FrameDefinition;
import com.gaea.plugin.pojo.csplugin.ParamSeq;
import com.gaea.plugin.pojo.csplugin.Protocol;
import com.gaea.service.plugin.EngineService;
import com.gaea.service.plugin.FrameService;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Engine service.
 */
@Service
public class EngineServiceImpl implements EngineService {
    @Autowired
    private MongoTemplate mongoTemplate;
    @Autowired
    private FrameService frameService;


    @Override
    public Engine saveEngine(Engine engine) {
        return mongoTemplate.save(engine);
    }


    @Override
    public Page<Engine> getAllEngine(Integer pageNum, Integer pageSize) {

        Pageable pageable = PageRequest.of(pageNum-1, pageSize);
        Query query = new Query().with(pageable);


        // 查询分页数据
        List<Engine> engines = mongoTemplate.find(query, Engine.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), Engine.class);

        // 创建并返回Page对象
        return new PageImpl<Engine>(engines, pageable, total);

    }

    @Override
    public Engine getEngineByKey(String keyedName) {
        //查询条件
        Query query=new Query(
                Criteria.where("_id")
                        .is(keyedName)
        );

        //执行修改
        Engine engine = mongoTemplate.findOne(query, Engine.class);
        return engine;
    }

    @Override
    public List<ParamSeq> getEngineParamByKey(String keyedName, String msgKey) {
        //查询条件
        Query query=new Query(
                Criteria.where("_id")
                        .is(keyedName)
                        .and("frameTemplates.msgKey")
                        .is(msgKey)
        );

        //执行修改
        List<ParamSeq> paramSeqs = mongoTemplate.find(query, ParamSeq.class);
        return paramSeqs;
    }

    @Override
    public Protocol getProtocolByKey(String keyedName) {
        Engine engine = getEngineByKey(keyedName);
        FrameDefinition frameDefinition = frameService.getFrameByKey(keyedName);
        Protocol protocol = new Protocol(keyedName, frameDefinition, engine);
        return protocol;
    }
}
