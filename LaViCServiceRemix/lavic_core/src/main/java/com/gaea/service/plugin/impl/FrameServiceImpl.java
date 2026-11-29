package com.gaea.service.plugin.impl;

import com.gaea.plugin.pojo.csplugin.Byte;
import com.gaea.plugin.pojo.csplugin.Enum;
import com.gaea.plugin.pojo.csplugin.FrameDefinition;
import com.gaea.service.plugin.FrameService;
import com.mongodb.client.result.UpdateResult;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageImpl;
import org.springframework.data.domain.PageRequest;
import org.springframework.data.domain.Pageable;
import org.springframework.data.mongodb.core.MongoTemplate;
import org.springframework.data.mongodb.core.query.Criteria;
import org.springframework.data.mongodb.core.query.Query;
import org.springframework.data.mongodb.core.query.Update;
import org.springframework.stereotype.Service;

import java.util.List;

/**
 * The type Frame service.
 */
@Service
public class FrameServiceImpl implements FrameService {
    @Autowired
    private MongoTemplate mongoTemplate;

    @Override
    public FrameDefinition saveFrame(FrameDefinition frame) {
        return mongoTemplate.save(frame);
    }


    @Override
    public Enum getEnumByName(String enumName) {
        System.out.println(enumName);
        Query query=new Query(
                Criteria.where("_id")
                        .is("64116fcc107bb902509be9b7")
                        .and("enums.name")
                        .is(enumName)
        );
        query.fields().include("enums");
        Update update = Update.update("enums.$.note", "绝对高度来源");
        UpdateResult result = mongoTemplate.updateFirst(query, update, "Frame");
        System.out.println(result.getUpsertedId());
        return null;
    }


    @Override
    public Boolean updateBytesByEnumNameAndBytes(String enumName, Byte by) {
        //查询条件
        Query query=new Query(
                Criteria.where("_id")
                        .is("64116fcc107bb902509be9b7")
        );

        //需要修改的内容
        Update update = Update.update("enums.$[out].bytes.$[inner].category", by.getCategory())
                .set("enums.$[out].bytes.$[inner].note", by.getNote());

        //过滤修改条件
        update.filterArray("inner.bytes",by.getBytes());
        update.filterArray("out.name",enumName);

        //执行修改
        UpdateResult result = mongoTemplate.upsert(query, update, "Frame");

        //返回修改数量>0
        return result.getModifiedCount()>0;
    }


    @Override
    public Boolean updateBytesByEnumByName(Enum en) {
        //查询条件
        Query query=new Query(
                Criteria.where("_id")
                        .is("64116fcc107bb902509be9b7")
                        .and("enums.name")
                        .is(en.getName())
        );

        //修改的数据
        Update update = Update.update("enums", en);

        //过滤修改条件
        update.filterArray("enums.$[inner].name",en.getName());

        //执行修改
        UpdateResult result = mongoTemplate.upsert(query, update, "Frame");
        return result.getModifiedCount()>0;
    }


    @Override
    public Page<FrameDefinition> getAllFrame(Integer pageNum, Integer pageSize) {

        Pageable pageable = PageRequest.of(pageNum-1, pageSize);
        Query query = new Query().with(pageable);


        // 查询分页数据
        List<FrameDefinition> frameDefinitions = mongoTemplate.find(query, FrameDefinition.class);

        // 查询总记录数
        long total = mongoTemplate.count(Query.of(query).limit(-1).skip(-1), FrameDefinition.class);

        // 创建并返回Page对象
        return new PageImpl<>(frameDefinitions, pageable, total);
    }


    @Override
    public FrameDefinition getFrameByKey(String keyedName) {
        return mongoTemplate.findById(keyedName,FrameDefinition.class);
    }
}

